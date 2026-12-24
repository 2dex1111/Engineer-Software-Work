#include "Solver/SolverService.h"

#include "Common/ProjectManager.h"
#include "Quality/AppLogger.h"
#include "Result/ResultFileIO.h"
#include "Solver/OpenRadiossDeck.h"
#include "Solver/OpenRadiossResult.h"
#include "Solver/SolverInputValidator.h"

#include <QDir>
#include <QDateTime>
#include <QFileInfo>
#include <QMetaType>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringList>
#include <QTimer>
#include <QtGlobal>

namespace TAS
{
    namespace
    {
        QStringList starterCandidates()
        {
            return {QStringLiteral("starter_win64.exe"), QStringLiteral("starter_win64_sp.exe"),
                    QStringLiteral("starter_win64_impi.exe")};
        }

        QStringList engineCandidates()
        {
            return {QStringLiteral("engine_win64.exe"), QStringLiteral("engine_win64_sp.exe"),
                    QStringLiteral("engine_win64_impi.exe")};
        }

        bool isFile(const QString& path)
        {
            const QFileInfo info(path);
            return info.exists() && info.isFile();
        }

        QString findInDirectory(const QString& directory, const QStringList& names)
        {
            for (const QString& name : names)
            {
                const QString candidate = QDir(directory).filePath(name);
                if (isFile(candidate))
                    return QDir::cleanPath(candidate);
            }
            return QString();
        }

        QString findFromRoot(const QString& root)
        {
            if (root.trimmed().isEmpty())
                return QString();
            const QDir base(root);
            for (const QString& relative : {QStringLiteral("exec"), QStringLiteral(".") })
            {
                const QString candidate = findInDirectory(base.filePath(relative), starterCandidates());
                if (!candidate.isEmpty())
                    return candidate;
            }
            return QString();
        }

        QString pathListSeparator()
        {
#ifdef Q_OS_WIN
            return QStringLiteral(";");
#else
            return QStringLiteral(":");
#endif
        }

        QString escapeRegex(const QString& text)
        {
            QString escaped;
            escaped.reserve(text.size() * 2);
            for (const QChar character : text)
            {
                if (character.isLetterOrNumber() || character == QLatin1Char('_'))
                {
                    escaped.append(character);
                }
                else
                {
                    escaped.append(QLatin1Char('\\'));
                    escaped.append(character);
                }
            }
            return escaped;
        }

        QProcessEnvironment radiossEnvironment(const QString& executablePath, int threads,
                                               const QString& workingDirectory)
        {
            QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
            const QFileInfo executable(executablePath);
            const QDir executableDir(executable.absolutePath());
            QDir installDir = executableDir;
            if (installDir.dirName().compare(QStringLiteral("exec"), Qt::CaseInsensitive) == 0)
                installDir.cdUp();
            const QString root = installDir.absolutePath();
            if (!root.isEmpty())
            {
                environment.insert(QStringLiteral("OPENRADIOSS_PATH"), QDir::toNativeSeparators(root));
                environment.insert(QStringLiteral("OPENCOURANT_PATH"), QDir::toNativeSeparators(root));
                const QString configuredCfg = environment.value(QStringLiteral("RAD_CFG_PATH"));
                if (configuredCfg.isEmpty() || !QDir(configuredCfg).exists())
                {
                    const QString cfg = QDir(root).filePath(QStringLiteral("hm_cfg_files"));
                    if (QDir(cfg).exists())
                        environment.insert(QStringLiteral("RAD_CFG_PATH"), QDir::toNativeSeparators(cfg));
                }
                const QString configuredH3d = environment.value(QStringLiteral("RAD_H3D_PATH"));
                if (configuredH3d.isEmpty() || !QDir(configuredH3d).exists())
                {
                    const QString h3d = QDir(root).filePath(QStringLiteral("extlib/h3d/lib/win64"));
                    if (QDir(h3d).exists())
                        environment.insert(QStringLiteral("RAD_H3D_PATH"), QDir::toNativeSeparators(h3d));
                }
            }
            if (!environment.contains(QStringLiteral("KMP_STACKSIZE")))
                environment.insert(QStringLiteral("KMP_STACKSIZE"), QStringLiteral("400m"));
            environment.insert(QStringLiteral("OMP_NUM_THREADS"), QString::number(qMax(1, threads)));

            // Intel Fortran/OpenRadioss 会使用 TEMP/TMP 创建运行文件；某些用户
            // 临时目录对子进程不可写时 Starter 会以退出码 43 失败。把子进程
            // 临时目录固定到求解工作目录内，避免继承不可用的系统临时目录。
            if (!workingDirectory.isEmpty())
            {
                const QString tempDirectory = QDir(workingDirectory).filePath(QStringLiteral("radioss_tmp"));
                if (QDir().mkpath(tempDirectory))
                {
                    environment.insert(QStringLiteral("TEMP"), QDir::toNativeSeparators(tempDirectory));
                    environment.insert(QStringLiteral("TMP"), QDir::toNativeSeparators(tempDirectory));
                }
            }

            QStringList pathEntries;
            if (!root.isEmpty())
            {
                for (const QString& relative : {QStringLiteral("extlib/hm_reader/win64"),
                                                 QStringLiteral("extlib/intelOneAPI_runtime/win64"),
                                                 QStringLiteral("extlib/h3d/lib/win64"),
                                                 QStringLiteral("exec")})
                {
                    const QString candidate = QDir(root).filePath(relative);
                    if (QDir(candidate).exists())
                        pathEntries.append(QDir::toNativeSeparators(candidate));
                }
            }
            if (!executableDir.absolutePath().isEmpty())
                pathEntries.append(QDir::toNativeSeparators(executableDir.absolutePath()));
            pathEntries.append(environment.value(QStringLiteral("PATH")));
            environment.insert(QStringLiteral("PATH"), pathEntries.join(pathListSeparator()));
            return environment;
        }
    }

    SolverService::SolverService(ProjectManager& manager, QObject* parent)
        : QObject(parent), m_manager(manager)
    {
        qRegisterMetaType<TAS::SolverService::State>("TAS::SolverService::State");
        m_timeout = new QTimer(this);
        m_timeout->setSingleShot(true);
        connect(m_timeout, &QTimer::timeout, this, &SolverService::onTimeout);
    }

    SolverService::~SolverService()
    {
        if (m_process != nullptr)
        {
            m_process->disconnect(this);
            m_process->kill();
            m_process->waitForFinished(1000);
            delete m_process;
            m_process = nullptr;
        }
        if (m_logFile.isOpen())
            m_logFile.close();
    }

    bool SolverService::isRunning() const
    {
        return m_state == State::Preparing || m_state == State::RunningStarter ||
               m_state == State::RunningEngine || m_state == State::Parsing;
    }

    QString SolverService::resolveWorkingDirectory(ProjectManager& manager, const SolverSettings& settings)
    {
        QString base;
        if (manager.hasFile())
            base = QFileInfo(manager.filePath()).absolutePath();
        else
            base = QDir::currentPath();
        const QString configured = settings.workingDirectory.trimmed();
        if (configured.isEmpty())
            return QDir::cleanPath(QDir(base).filePath(QStringLiteral("solver_work")));
        if (QDir::isAbsolutePath(configured))
            return QDir::cleanPath(configured);
        return QDir::cleanPath(QDir(base).filePath(configured));
    }

    bool SolverService::resolveExecutables(const SolverSettings& settings, QString* starter,
                                           QString* engine, QString* error)
    {
        const QString configuredStarter = settings.executablePath.trimmed();
        const QString configuredEngine = settings.enginePath.trimmed();
        QString starterPath;
        QString enginePath;

        const auto resolveStarterInput = [](const QString& value) {
            if (value.isEmpty())
                return QString();
            const QFileInfo info(value);
            if (info.isDir())
            {
                for (const QString& relative : {QStringLiteral("exec"), QStringLiteral(".")})
                {
                    const QString candidate =
                        findInDirectory(QDir(value).filePath(relative), starterCandidates());
                    if (!candidate.isEmpty())
                        return candidate;
                }
                return QString();
            }
            return isFile(value) ? QDir::cleanPath(info.absoluteFilePath()) : QString();
        };

        starterPath = resolveStarterInput(configuredStarter);
        if (starterPath.isEmpty() && configuredStarter.isEmpty())
        {
            for (const QString& variable : {QStringLiteral("OPENRADIOSS_PATH"),
                                             QStringLiteral("OPENCOURANT_PATH")})
            {
                starterPath = findFromRoot(qEnvironmentVariable(variable.toLatin1().constData()));
                if (!starterPath.isEmpty())
                    break;
            }
            if (starterPath.isEmpty())
            {
                const QString fastcaeRoot = qEnvironmentVariable("FASTCAE_ROOT");
                if (!fastcaeRoot.isEmpty())
                {
                    const QDir root(fastcaeRoot);
                    for (const QString& relative : {QStringLiteral("可执行程序/AppRadioss/OpenRadioss"),
                                                    QStringLiteral("可执行程序/AppRadioss/OpenRadioss/exec")})
                    {
                        starterPath = findInDirectory(root.filePath(relative), starterCandidates());
                        if (!starterPath.isEmpty())
                            break;
                    }
                }
            }
            if (starterPath.isEmpty())
            {
                for (const QString& name : starterCandidates())
                {
                    starterPath = QStandardPaths::findExecutable(name);
                    if (!starterPath.isEmpty())
                        break;
                }
            }
        }

        if (!configuredEngine.isEmpty())
        {
            const QFileInfo info(configuredEngine);
            if (info.isDir())
                enginePath = findInDirectory(configuredEngine, engineCandidates());
            else if (isFile(configuredEngine))
                enginePath = QDir::cleanPath(info.absoluteFilePath());
            if (enginePath.isEmpty())
            {
                if (error != nullptr)
                {
                    *error = QStringLiteral("指定的 OpenRadioss Engine 可执行文件不存在：%1。")
                                 .arg(configuredEngine);
                }
                return false;
            }
        }
        if (enginePath.isEmpty() && !starterPath.isEmpty())
        {
            const QFileInfo starterInfo(starterPath);
            QString siblingName = starterInfo.fileName();
            siblingName.replace(QStringLiteral("starter"), QStringLiteral("engine"), Qt::CaseInsensitive);
            const QString sibling = starterInfo.absoluteDir().filePath(siblingName);
            if (isFile(sibling))
                enginePath = QDir::cleanPath(sibling);
            else
                enginePath = findInDirectory(starterInfo.absolutePath(), engineCandidates());
        }

        if (starterPath.isEmpty())
        {
            if (error != nullptr)
            {
                *error = QStringLiteral("未找到 OpenRadioss Starter 可执行文件。请在“求解设置”中指定 "
                                        "starter_win64.exe，或设置 OPENRADIOSS_PATH/OPENCOURANT_PATH 环境变量。");
            }
            return false;
        }
        if (enginePath.isEmpty())
        {
            if (error != nullptr)
            {
                *error = QStringLiteral("未找到 OpenRadioss Engine 可执行文件。请指定 engine_win64.exe，"
                                        "或将其放在 Starter 同目录。");
            }
            return false;
        }
        if (starter != nullptr)
            *starter = starterPath;
        if (engine != nullptr)
            *engine = enginePath;
        return true;
    }

    void SolverService::setState(State state)
    {
        if (m_state == state)
            return;
        m_state = state;
        emit stateChanged(state);
    }

    void SolverService::appendLog(const QString& text)
    {
        if (text.isEmpty())
            return;
        if (m_logFile.isOpen())
        {
            m_logFile.write(text.toUtf8());
            m_logFile.flush();
        }
        emit logMessage(text);
    }

    void SolverService::appendLogLine(const QString& line)
    {
        appendLog(line + QLatin1Char('\n'));
    }

    void SolverService::cleanupProcess()
    {
        if (m_process != nullptr)
        {
            m_process->disconnect(this);
            m_process->deleteLater();
            m_process = nullptr;
        }
    }

    bool SolverService::removeOldOutputs(QString* error)
    {
        QDir dir(m_workingDirectory);
        const QString escaped = escapeRegex(m_runRoot);
        const QRegularExpression pattern(
            QStringLiteral("^%1(?:_\\d{4}(?:_\\d{4})?\\.(?:sty|out|ctl|rst)|A\\d{3}|T\\d{2})\\b")
                .arg(escaped));
        bool removedAll = true;
        const QStringList entries = dir.entryList(QDir::Files | QDir::NoDotAndDotDot);
        for (const QString& name : entries)
        {
            if (!pattern.match(name).hasMatch())
                continue;
            if (!QFile::remove(dir.filePath(name)))
                removedAll = false;
        }
        if (!removedAll)
        {
            if (error != nullptr)
                *error = QStringLiteral("无法清理求解工作目录中的旧输出文件，请确认没有其他求解任务正在使用该目录。");
            return false;
        }
        return true;
    }

    bool SolverService::start(QString* error)
    {
        if (isRunning())
        {
            if (error != nullptr)
                *error = QStringLiteral("已有求解任务正在运行。");
            return false;
        }
        m_finishedEmitted = false;
        m_cancelRequested = false;
        m_timedOut = false;
        m_lastError.clear();
        m_lastResultFile.clear();
        m_lastLogFile.clear();
        m_lastStructuredLogFile.clear();
        m_workingDirectory.clear();
        m_runRoot.clear();
        m_currentStage.clear();
        m_commandSummary.clear();
        m_processOutput.clear();
        m_lastExitCode = -1;
        m_lastNormalExit = false;
        m_elapsedTimer.start();
        setState(State::Preparing);

        const TASProject project = m_manager.project();
        const SolverValidationResult validation = SolverInputValidator::validateAll(project);
        if (!validation.ok())
        {
            const QString message = validation.errors.join(QLatin1Char('\n'));
            if (error != nullptr)
                *error = message;
            complete(false, State::Failed, message);
            return false;
        }
        for (const QString& warning : validation.warnings)
            appendLogLine(QStringLiteral("[警告] %1").arg(warning));

        if (!resolveExecutables(project.solver, &m_starterPath, &m_enginePath, error))
        {
            complete(false, State::Failed, error != nullptr ? *error : QStringLiteral("未找到求解器。"));
            return false;
        }
        m_workingDirectory = resolveWorkingDirectory(m_manager, project.solver);
        QDir workDir(m_workingDirectory);
        if (!workDir.exists() && !QDir().mkpath(m_workingDirectory))
        {
            const QString message = QStringLiteral("无法创建求解工作目录：%1。").arg(m_workingDirectory);
            if (error != nullptr)
                *error = message;
            complete(false, State::Failed, message);
            return false;
        }
        if (!OpenRadiossDeck::resolveRunRoot(project.solver.inputFileName, &m_runRoot, error))
        {
            complete(false, State::Failed, error != nullptr ? *error : QStringLiteral("输入文件名无效。"));
            return false;
        }
        m_starterFile = OpenRadiossDeck::starterFileName(m_runRoot);
        m_engineFile = OpenRadiossDeck::engineFileName(m_runRoot);

        if (!removeOldOutputs(error))
        {
            complete(false, State::Failed, error != nullptr ? *error : QStringLiteral("无法清理旧结果。"));
            return false;
        }

        QString starterText;
        QString engineText;
        if (!OpenRadiossDeck::generateStarter(project, &starterText, error) ||
            !OpenRadiossDeck::generateEngine(project, project.solver, &engineText, error))
        {
            complete(false, State::Failed, error != nullptr ? *error : QStringLiteral("生成求解输入失败。"));
            return false;
        }

        const auto writeText = [&workDir](const QString& fileName, const QString& text, QString* writeError) {
            QSaveFile file(workDir.filePath(fileName));
            if (!file.open(QIODevice::WriteOnly))
            {
                if (writeError != nullptr)
                    *writeError = QStringLiteral("无法写入求解输入文件：%1。").arg(file.fileName());
                return false;
            }
            file.write(text.toLatin1());
            if (!file.commit())
            {
                if (writeError != nullptr)
                    *writeError = QStringLiteral("保存求解输入文件失败：%1。").arg(file.fileName());
                return false;
            }
            return true;
        };
        if (!writeText(m_starterFile, starterText, error) ||
            !writeText(m_engineFile, engineText, error))
        {
            complete(false, State::Failed, error != nullptr ? *error : QStringLiteral("写入求解输入失败。"));
            return false;
        }

        m_lastLogFile = workDir.filePath(QStringLiteral("solver_run.log"));
        m_logFile.setFileName(m_lastLogFile);
        if (!m_logFile.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            const QString message = QStringLiteral("无法创建求解日志：%1。").arg(m_lastLogFile);
            if (error != nullptr)
                *error = message;
            complete(false, State::Failed, message);
            return false;
        }
        appendLogLine(QStringLiteral("=== TAS 求解任务 ==="));
        appendLogLine(QStringLiteral("工程：%1").arg(project.name));
        appendLogLine(QStringLiteral("当前工况：%1").arg(SolverInputValidator::activeLoadCaseName(project)));
        appendLogLine(QStringLiteral("求解器：%1").arg(project.solver.solverName));
        appendLogLine(QStringLiteral("Starter：%1").arg(m_starterPath));
        appendLogLine(QStringLiteral("Engine：%1").arg(m_enginePath));
        appendLogLine(QStringLiteral("工作目录：%1").arg(m_workingDirectory));
        appendLogLine(QStringLiteral("输入：%1 / %2").arg(m_starterFile, m_engineFile));
        appendLogLine(QStringLiteral("分析方式：%1").arg(project.solver.analysisMethod));

        m_timeout->start(qMax(1, project.solver.timeoutSeconds) * 1000);
        m_currentStage = QStringLiteral("Starter");
        setState(State::RunningStarter);
        if (!startStage(m_starterPath, m_starterFile))
        {
            if (error != nullptr)
                *error = m_lastError;
            return false;
        }
        return true;
    }

    bool SolverService::startStage(const QString& program, const QString& inputFileName)
    {
        cleanupProcess();
        m_process = new QProcess(this);
        m_process->setProcessChannelMode(QProcess::MergedChannels);
        m_process->setWorkingDirectory(m_workingDirectory);
        m_process->setProcessEnvironment(radiossEnvironment(program, m_manager.project().solver.threads,
                                                             m_workingDirectory));
        m_process->setProgram(program);
        m_process->setArguments(QStringList() << QStringLiteral("-i") << inputFileName
                                               << QStringLiteral("-nt")
                                               << QString::number(qMax(1, m_manager.project().solver.threads)));
        connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                this, &SolverService::onProcessFinished);
        connect(m_process, &QProcess::readyReadStandardOutput, this, &SolverService::onProcessReadyRead);
        connect(m_process, &QProcess::errorOccurred, this, &SolverService::onProcessError);
        appendLogLine(QStringLiteral("--- 启动 %1：%2 -i %3 -nt %4 ---")
                          .arg(m_currentStage, program, inputFileName,
                               QString::number(qMax(1, m_manager.project().solver.threads))));
        if (!m_commandSummary.isEmpty())
            m_commandSummary += QStringLiteral("; ");
        m_commandSummary += QStringLiteral("%1 -i %2 -nt %3")
                                .arg(program, inputFileName,
                                     QString::number(qMax(1, m_manager.project().solver.threads)));
        m_process->start();
        return true;
    }

    void SolverService::onProcessReadyRead()
    {
        if (m_process != nullptr)
        {
            const QByteArray data = m_process->readAllStandardOutput();
            if (data.isEmpty())
                return;
            m_processOutput.append(data);
            appendLog(QString::fromLocal8Bit(data));
        }
    }

    void SolverService::onProcessError(QProcess::ProcessError error)
    {
        if (error != QProcess::FailedToStart)
            return;
        const QString message = QStringLiteral("%1 启动失败：%2")
                                    .arg(m_currentStage,
                                         m_process != nullptr ? m_process->errorString()
                                                              : QStringLiteral("未知错误"));
        fail(message);
    }

    void SolverService::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
    {
        onProcessReadyRead();
        m_lastExitCode = exitCode;
        m_lastNormalExit = exitStatus == QProcess::NormalExit;
        if (m_cancelRequested)
        {
            complete(false, State::Cancelled, QStringLiteral("求解已取消。"));
            return;
        }
        if (m_timedOut)
        {
            complete(false, State::Failed, QStringLiteral("求解超时（%1 秒），已终止求解器。")
                                           .arg(m_manager.project().solver.timeoutSeconds));
            return;
        }
        if (exitStatus != QProcess::NormalExit || exitCode != 0)
        {
            fail(QStringLiteral("%1 异常退出：退出码 %2。\n%3")
                     .arg(m_currentStage).arg(exitCode)
                     .arg(listingTail(QDir(m_workingDirectory).filePath(
                                          m_runRoot + (m_currentStage == QStringLiteral("Starter")
                                                           ? QStringLiteral("_0000.out")
                                                           : QStringLiteral("_0001.out"))))));
            return;
        }

        const QString listingName = m_runRoot +
                                    (m_currentStage == QStringLiteral("Starter") ? QStringLiteral("_0000.out")
                                                                                 : QStringLiteral("_0001.out"));
        const QString listingPath = QDir(m_workingDirectory).filePath(listingName);
        QString listingError;
        if (!checkListing(listingPath, &listingError))
        {
            fail(QStringLiteral("%1 未正常结束：%2\n%3").arg(m_currentStage, listingError,
                                                              listingTail(listingPath)));
            return;
        }

        if (m_currentStage == QStringLiteral("Starter"))
        {
            appendLogLine(QStringLiteral("--- Starter 完成，开始 Engine ---"));
            m_currentStage = QStringLiteral("Engine");
            setState(State::RunningEngine);
            startStage(m_enginePath, m_engineFile);
            return;
        }

        setState(State::Parsing);
        QString styPath;
        QVector<NodeResult> nodeResults;
        double resultTime = 0.0;
        QString parseError;
        if (!OpenRadiossResult::findLatestSty(m_workingDirectory, m_runRoot, &styPath,
                                               nodeResults, &resultTime, &parseError))
        {
            fail(QStringLiteral("读取求解结果失败：%1").arg(parseError));
            return;
        }
        appendLogLine(QStringLiteral("读取结果：%1（T=%2）")
                          .arg(styPath, QString::number(resultTime, 'g', 12)));

        const TASProject project = m_manager.project();
        QVector<ElementResult> elementResults;
        if (!OpenRadiossResult::buildResults(project, nodeResults, elementResults, &parseError))
        {
            fail(QStringLiteral("计算杆件轴力失败：%1").arg(parseError));
            return;
        }

        QString outputName = project.solver.outputFileName.trimmed();
        if (outputName.isEmpty())
            outputName = QStringLiteral("tas_results.tasres");
        if (QFileInfo(outputName).suffix().isEmpty())
            outputName += QStringLiteral(".tasres");
        const QString resultPath = QDir::isAbsolutePath(outputName)
                                       ? QDir::cleanPath(outputName)
                                       : QDir(m_workingDirectory).filePath(outputName);
        QDir().mkpath(QFileInfo(resultPath).absolutePath());

        TASProject withResults = project;
        withResults.nodeResults = nodeResults;
        withResults.elementResults = elementResults;
        QString exportError;
        if (!ResultFileIO::exportJson(withResults, resultPath, &exportError))
        {
            fail(QStringLiteral("写入结果文件失败：%1").arg(exportError));
            return;
        }

        TASProject& live = m_manager.mutableProject();
        live.nodeResults = nodeResults;
        live.elementResults = elementResults;
        m_manager.markModified();
        m_lastResultFile = resultPath;
        const QString message =
            QStringLiteral("求解完成：%1 个节点位移、%2 个杆件轴力；结果文件：%3")
                .arg(nodeResults.size()).arg(elementResults.size()).arg(resultPath);
        complete(true, State::Succeeded, message);
    }

    bool SolverService::checkListing(const QString& listingPath, QString* error) const
    {
        QFile file(listingPath);
        if (!file.open(QIODevice::ReadOnly))
        {
            if (error != nullptr)
                *error = QStringLiteral("找不到求解器输出文件：%1。").arg(listingPath);
            return false;
        }
        const QString text = QString::fromLatin1(file.readAll());
        if (text.contains(QStringLiteral("NORMAL TERMINATION"), Qt::CaseInsensitive))
            return true;
        if (error != nullptr)
            *error = QStringLiteral("求解器输出中没有 NORMAL TERMINATION。");
        return false;
    }

    QString SolverService::listingTail(const QString& listingPath, int maxChars) const
    {
        QFile file(listingPath);
        if (!file.open(QIODevice::ReadOnly))
            return QString();
        const qint64 size = file.size();
        if (size > maxChars)
            file.seek(size - maxChars);
        return QString::fromLatin1(file.readAll());
    }

    void SolverService::onTimeout()
    {
        if (!isRunning())
            return;
        m_timedOut = true;
        appendLogLine(QStringLiteral("--- 求解超时，终止进程 ---"));
        if (m_process != nullptr)
            m_process->kill();
        else
            complete(false, State::Failed, QStringLiteral("求解超时。"));
    }

    void SolverService::cancel()
    {
        if (!isRunning())
            return;
        m_cancelRequested = true;
        appendLogLine(QStringLiteral("--- 用户取消求解 ---"));
        if (m_process != nullptr)
            m_process->kill();
        else
            complete(false, State::Cancelled, QStringLiteral("求解已取消。"));
    }

    void SolverService::complete(bool success, State terminalState, const QString& message)
    {
        if (m_finishedEmitted)
            return;
        m_finishedEmitted = true;
        if (m_timeout != nullptr)
            m_timeout->stop();
        cleanupProcess();
        if (success)
            m_lastError.clear();
        else
            m_lastError = message;
        setState(terminalState);
        appendLogLine(message);
        if (m_logFile.isOpen())
            m_logFile.close();
        if (!m_workingDirectory.isEmpty() && m_elapsedTimer.isValid())
        {
            AppLogger logger(m_workingDirectory);
            QString logError;
            if (logger.logSolverRun(m_manager.project().solver.solverName,
                                    m_commandSummary,
                                    m_workingDirectory,
                                    m_lastExitCode,
                                    m_lastNormalExit,
                                    m_timedOut,
                                    m_elapsedTimer.elapsed(),
                                    m_processOutput,
                                    QByteArray(),
                                    &logError))
            {
                m_lastStructuredLogFile =
                    logger.logFilePath(QDateTime::currentDateTimeUtc().date());
            }
            else
            {
                appendLogLine(QStringLiteral("[警告] 结构化求解日志写入失败：%1").arg(logError));
            }
        }
        emit finished(success, message);
    }

    void SolverService::fail(const QString& message)
    {
        complete(false, State::Failed, message);
    }
}
