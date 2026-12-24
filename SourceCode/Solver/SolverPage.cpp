#include "Solver/SolverPage.h"

#include "Common/ProjectManager.h"
#include "Solver/SolverInputValidator.h"

#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QTextCursor>
#include <QVBoxLayout>

#include <cmath>

namespace TAS
{
    namespace
    {
        QString numberText(double value)
        {
            return QString::number(value, 'g', 17);
        }

        bool parseNumber(const QLineEdit* field, double& value, const QString& label, QString* error)
        {
            const QString text = field->text().trimmed();
            if (text.isEmpty())
            {
                value = 0.0;
                return true;
            }
            bool ok = false;
            QLocale locale = QLocale::c();
            locale.setNumberOptions(QLocale::RejectGroupSeparator);
            value = locale.toDouble(text, &ok);
            if (!ok || !std::isfinite(value))
            {
                if (error != nullptr)
                    *error = QStringLiteral("%1 必须是有限数值（小数点使用 .）。").arg(label);
                return false;
            }
            return true;
        }

        bool sameSettings(const SolverSettings& left, const SolverSettings& right)
        {
            return left.solverName == right.solverName &&
                   left.executablePath == right.executablePath &&
                   left.enginePath == right.enginePath &&
                   left.workingDirectory == right.workingDirectory &&
                   left.inputFileName == right.inputFileName &&
                   left.outputFileName == right.outputFileName &&
                   left.analysisMethod == right.analysisMethod &&
                   left.density == right.density &&
                   left.relaxationPeriod == right.relaxationPeriod &&
                   left.relaxationTime == right.relaxationTime &&
                   left.threads == right.threads &&
                   left.timeoutSeconds == right.timeoutSeconds;
        }

        QWidget* pathRow(QLineEdit* edit, QPushButton* button)
        {
            auto* widget = new QWidget;
            auto* layout = new QHBoxLayout(widget);
            layout->setContentsMargins(0, 0, 0, 0);
            layout->setSpacing(6);
            layout->addWidget(edit, 1);
            layout->addWidget(button);
            return widget;
        }
    }

    SolverPage::SolverPage(ProjectManager& manager, QWidget* parent)
        : QWidget(parent), m_manager(manager)
    {
        setObjectName(QStringLiteral("solverPage"));
        m_service = new SolverService(m_manager, this);
        buildUi();

        connect(&m_manager, &ProjectManager::projectChanged, this, &SolverPage::refreshFromProject);
        connect(m_service, &SolverService::stateChanged, this, &SolverPage::onStateChanged);
        connect(m_service, &SolverService::finished, this, &SolverPage::onFinished);
        connect(m_service, &SolverService::logMessage, this, &SolverPage::onLogMessage);
        connect(m_method, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this](int) { updateAnalysisFields(); });
        refreshFromProject();
    }

    SolverPage::~SolverPage()
    {
        if (m_service != nullptr)
            m_service->cancel();
    }

    void SolverPage::buildUi()
    {
        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(0, 0, 0, 0);

        auto* scroll = new QScrollArea(this);
        scroll->setObjectName(QStringLiteral("solverScroll"));
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        auto* content = new QWidget(scroll);
        auto* layout = new QVBoxLayout(content);
        layout->setContentsMargins(24, 20, 24, 20);
        layout->setSpacing(12);
        scroll->setWidget(content);
        root->addWidget(scroll);

        auto* title = new QLabel(QStringLiteral("求解计算"), content);
        QFont titleFont = title->font();
        titleFont.setPointSize(16);
        titleFont.setBold(true);
        title->setFont(titleFont);
        layout->addWidget(title);

        auto* subtitle = new QLabel(
            QStringLiteral("成员5：OpenRadioss 求解适配 · 输入生成 / 进程调用 / 结果回填"), content);
        subtitle->setStyleSheet(QStringLiteral("color: #555555;"));
        layout->addWidget(subtitle);

        auto* summaryGroup = new QGroupBox(QStringLiteral("工程摘要"), content);
        auto* summaryLayout = new QVBoxLayout(summaryGroup);
        m_summary = new QLabel(summaryGroup);
        m_summary->setObjectName(QStringLiteral("solverSummary"));
        m_summary->setWordWrap(true);
        m_summary->setTextInteractionFlags(Qt::TextSelectableByMouse);
        summaryLayout->addWidget(m_summary);
        layout->addWidget(summaryGroup);

        m_settingsGroup = new QGroupBox(QStringLiteral("求解器配置"), content);
        auto* settingsForm = new QFormLayout(m_settingsGroup);
        m_solverName = new QLineEdit(m_settingsGroup);
        m_solverName->setObjectName(QStringLiteral("solverNameEdit"));
        m_solverName->setToolTip(QStringLiteral("当前仅支持 OpenRadioss 或兼容分支 OpenCourant"));
        settingsForm->addRow(QStringLiteral("求解器名称"), m_solverName);

        m_starter = new QLineEdit(m_settingsGroup);
        m_starter->setObjectName(QStringLiteral("solverStarterPath"));
        m_starter->setPlaceholderText(QStringLiteral("starter_win64.exe，留空自动探测"));
        auto* starterBrowse = new QPushButton(QStringLiteral("浏览..."), m_settingsGroup);
        connect(starterBrowse, &QPushButton::clicked, this, &SolverPage::browseStarter);
        settingsForm->addRow(QStringLiteral("Starter 程序"), pathRow(m_starter, starterBrowse));

        m_engine = new QLineEdit(m_settingsGroup);
        m_engine->setObjectName(QStringLiteral("solverEnginePath"));
        m_engine->setPlaceholderText(QStringLiteral("engine_win64.exe，留空与 Starter 同目录自动探测"));
        auto* engineBrowse = new QPushButton(QStringLiteral("浏览..."), m_settingsGroup);
        connect(engineBrowse, &QPushButton::clicked, this, &SolverPage::browseEngine);
        settingsForm->addRow(QStringLiteral("Engine 程序"), pathRow(m_engine, engineBrowse));

        m_workDir = new QLineEdit(m_settingsGroup);
        m_workDir->setObjectName(QStringLiteral("solverWorkingDirectory"));
        m_workDir->setPlaceholderText(QStringLiteral("留空则使用工程目录/solver_work"));
        auto* workBrowse = new QPushButton(QStringLiteral("浏览..."), m_settingsGroup);
        connect(workBrowse, &QPushButton::clicked, this, &SolverPage::browseWorkingDirectory);
        settingsForm->addRow(QStringLiteral("工作目录"), pathRow(m_workDir, workBrowse));

        m_inputFile = new QLineEdit(m_settingsGroup);
        m_inputFile->setObjectName(QStringLiteral("solverInputFileName"));
        m_inputFile->setToolTip(QStringLiteral("可填根名或 *_0000.rad；实际生成 Runname_0000.rad 与 Runname_0001.rad"));
        settingsForm->addRow(QStringLiteral("输入文件名"), m_inputFile);

        m_outputFile = new QLineEdit(m_settingsGroup);
        m_outputFile->setObjectName(QStringLiteral("solverOutputFileName"));
        m_outputFile->setToolTip(QStringLiteral("求解完成后写出的 .tasres 结果文件"));
        settingsForm->addRow(QStringLiteral("结果文件名"), m_outputFile);
        layout->addWidget(m_settingsGroup);

        m_analysisGroup = new QGroupBox(QStringLiteral("分析参数"), content);
        auto* analysisForm = new QFormLayout(m_analysisGroup);
        m_method = new QComboBox(m_analysisGroup);
        m_method->setObjectName(QStringLiteral("solverMethodCombo"));
        m_method->addItem(QStringLiteral("显式动力松弛（推荐）"), QStringLiteral("dynamic-relaxation"));
        m_method->addItem(QStringLiteral("隐式线性静力（需要 MUMPS）"), QStringLiteral("implicit-linear"));
        analysisForm->addRow(QStringLiteral("分析方式"), m_method);

        m_threads = new QSpinBox(m_analysisGroup);
        m_threads->setObjectName(QStringLiteral("solverThreads"));
        m_threads->setRange(1, 256);
        analysisForm->addRow(QStringLiteral("求解线程数"), m_threads);

        m_timeout = new QSpinBox(m_analysisGroup);
        m_timeout->setObjectName(QStringLiteral("solverTimeout"));
        m_timeout->setRange(1, 86400);
        m_timeout->setSuffix(QStringLiteral(" s"));
        analysisForm->addRow(QStringLiteral("超时时间"), m_timeout);

        m_period = new QLineEdit(m_analysisGroup);
        m_period->setObjectName(QStringLiteral("solverRelaxationPeriod"));
        m_period->setPlaceholderText(QStringLiteral("0 表示按质量/刚度自动估算"));
        analysisForm->addRow(QStringLiteral("动力松弛周期（s）"), m_period);

        m_relaxTime = new QLineEdit(m_analysisGroup);
        m_relaxTime->setObjectName(QStringLiteral("solverRelaxationTime"));
        m_relaxTime->setPlaceholderText(QStringLiteral("0 表示 20 倍阻尼周期"));
        analysisForm->addRow(QStringLiteral("动力松弛总时长（s）"), m_relaxTime);

        m_density = new QLineEdit(m_analysisGroup);
        m_density->setObjectName(QStringLiteral("solverDensity"));
        m_density->setPlaceholderText(QStringLiteral("0 表示按单位体系取默认值"));
        analysisForm->addRow(QStringLiteral("材料密度"), m_density);

        auto* analysisHint = new QLabel(
            QStringLiteral("说明：动力松弛用显式时间积分逼近静力平衡，报告需记录与理论解的误差；"
                           "隐式线性静力需要求解器带 MUMPS，Windows 社区版通常不带。"), m_analysisGroup);
        analysisHint->setWordWrap(true);
        analysisHint->setStyleSheet(QStringLiteral("color: #666666;"));
        analysisForm->addRow(analysisHint);
        layout->addWidget(m_analysisGroup);

        m_validation = new QLabel(content);
        m_validation->setObjectName(QStringLiteral("solverValidation"));
        m_validation->setWordWrap(true);
        m_validation->setTextInteractionFlags(Qt::TextSelectableByMouse);
        layout->addWidget(m_validation);

        auto* buttons = new QHBoxLayout;
        m_detectButton = new QPushButton(QStringLiteral("自动探测求解器"), content);
        m_detectButton->setObjectName(QStringLiteral("solverDetectButton"));
        m_checkButton = new QPushButton(QStringLiteral("检查输入"), content);
        m_checkButton->setObjectName(QStringLiteral("solverCheckButton"));
        m_runButton = new QPushButton(QStringLiteral("开始求解"), content);
        m_runButton->setObjectName(QStringLiteral("solverRunButton"));
        m_runButton->setDefault(true);
        m_cancelButton = new QPushButton(QStringLiteral("取消"), content);
        m_cancelButton->setObjectName(QStringLiteral("solverCancelButton"));
        m_cancelButton->setEnabled(false);
        m_resultButton = new QPushButton(QStringLiteral("查看结果"), content);
        m_resultButton->setObjectName(QStringLiteral("solverResultButton"));
        m_resultButton->setEnabled(false);
        buttons->addWidget(m_detectButton);
        buttons->addWidget(m_checkButton);
        buttons->addWidget(m_runButton);
        buttons->addWidget(m_cancelButton);
        buttons->addStretch(1);
        buttons->addWidget(m_resultButton);
        layout->addLayout(buttons);

        connect(m_detectButton, &QPushButton::clicked, this, &SolverPage::autoDetect);
        connect(m_checkButton, &QPushButton::clicked, this, &SolverPage::checkInput);
        connect(m_runButton, &QPushButton::clicked, this, &SolverPage::startSolve);
        connect(m_cancelButton, &QPushButton::clicked, this, &SolverPage::cancelSolve);
        connect(m_resultButton, &QPushButton::clicked, this, &SolverPage::resultRequested);

        m_status = new QLabel(QStringLiteral("空闲"), content);
        m_status->setObjectName(QStringLiteral("solverStatus"));
        m_status->setWordWrap(true);
        layout->addWidget(m_status);

        m_progress = new QProgressBar(content);
        m_progress->setObjectName(QStringLiteral("solverProgress"));
        m_progress->setRange(0, 100);
        m_progress->setValue(0);
        layout->addWidget(m_progress);

        auto* logGroup = new QGroupBox(QStringLiteral("求解日志"), content);
        auto* logLayout = new QVBoxLayout(logGroup);
        m_log = new QPlainTextEdit(logGroup);
        m_log->setObjectName(QStringLiteral("solverLog"));
        m_log->setReadOnly(true);
        m_log->setMaximumBlockCount(5000);
        m_log->setMinimumHeight(160);
        QFont mono = m_log->font();
        mono.setFamily(QStringLiteral("Consolas"));
        m_log->setFont(mono);
        logLayout->addWidget(m_log);
        layout->addWidget(logGroup, 1);

        m_resultLabel = new QLabel(content);
        m_resultLabel->setObjectName(QStringLiteral("solverResultLabel"));
        m_resultLabel->setWordWrap(true);
        m_resultLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        layout->addWidget(m_resultLabel);

        auto* hint = new QLabel(
            QStringLiteral("提示：求解只针对当前激活工况的节点荷载；结果以受拉为正、受压为负，"
                           "位移使用工程单位体系。"), content);
        hint->setWordWrap(true);
        hint->setStyleSheet(QStringLiteral("color: #666666;"));
        layout->addWidget(hint);
    }

    void SolverPage::updateAnalysisFields()
    {
        const bool implicit = m_method->currentData().toString() == QStringLiteral("implicit-linear");
        m_period->setEnabled(!implicit);
        m_relaxTime->setEnabled(!implicit);
    }

    void SolverPage::updateSummary()
    {
        const TASProject& project = m_manager.project();
        m_summary->setText(
            QStringLiteral("工程：%1\n单位体系：%2\n节点 %3 / 杆件 %4 / 当前工况荷载 %5 / 约束 %6\n"
                           "当前工况：%7\n求解器：%8")
                .arg(project.name)
                .arg(project.unitSystem.isEmpty() ? QStringLiteral("（未设置）") : project.unitSystem)
                .arg(project.nodes.size())
                .arg(project.elements.size())
                .arg(project.loads.size())
                .arg(project.boundaryConditions.size())
                .arg(SolverInputValidator::activeLoadCaseName(project))
                .arg(project.solver.solverName.isEmpty() ? QStringLiteral("（未配置）")
                                                         : project.solver.solverName));
        const bool hasResults = !project.nodeResults.isEmpty() || !project.elementResults.isEmpty();
        m_resultButton->setEnabled(hasResults && !m_service->isRunning());
        if (hasResults && m_resultLabel->text().isEmpty())
        {
            m_resultLabel->setText(QStringLiteral("当前工程已有结果：%1 个节点位移、%2 个杆件轴力。")
                                       .arg(project.nodeResults.size())
                                       .arg(project.elementResults.size()));
        }
    }

    void SolverPage::refreshFromProject()
    {
        const TASProject& project = m_manager.project();
        if (!m_service->isRunning())
        {
            m_solverName->setText(project.solver.solverName);
            m_starter->setText(project.solver.executablePath);
            m_engine->setText(project.solver.enginePath);
            m_workDir->setText(project.solver.workingDirectory);
            m_inputFile->setText(project.solver.inputFileName);
            m_outputFile->setText(project.solver.outputFileName);
            m_threads->setValue(qMax(1, project.solver.threads));
            m_timeout->setValue(qMax(1, project.solver.timeoutSeconds));
            m_period->setText(numberText(project.solver.relaxationPeriod));
            m_relaxTime->setText(numberText(project.solver.relaxationTime));
            m_density->setText(numberText(project.solver.density));
            const int methodIndex = m_method->findData(
                project.solver.analysisMethod.trimmed().isEmpty()
                    ? QStringLiteral("dynamic-relaxation")
                    : project.solver.analysisMethod.trimmed());
            m_method->setCurrentIndex(methodIndex >= 0 ? methodIndex : 0);
            updateAnalysisFields();
            const QString defaultWorkDir =
                SolverService::resolveWorkingDirectory(m_manager, project.solver);
            m_workDir->setPlaceholderText(QStringLiteral("留空则使用：%1").arg(defaultWorkDir));
        }
        updateSummary();
        showValidation(SolverInputValidator::validateAll(project));
    }

    void SolverPage::showValidation(const SolverValidationResult& result)
    {
        if (!result.errors.isEmpty())
        {
            QString text = QStringLiteral("输入检查发现 %1 个问题：").arg(result.errors.size());
            for (const QString& error : result.errors)
                text += QStringLiteral("\n· %1").arg(error);
            m_validation->setText(text);
            m_validation->setStyleSheet(QStringLiteral("color: #a40000;"));
            return;
        }
        if (!result.warnings.isEmpty())
        {
            QString text = QStringLiteral("输入检查通过（%1 个警告）：").arg(result.warnings.size());
            for (const QString& warning : result.warnings)
                text += QStringLiteral("\n· %1").arg(warning);
            m_validation->setText(text);
            m_validation->setStyleSheet(QStringLiteral("color: #8a4b00;"));
            return;
        }
        m_validation->setText(QStringLiteral("输入检查通过。"));
        m_validation->setStyleSheet(QStringLiteral("color: #1b6e20;"));
    }

    SolverSettings SolverPage::settingsFromUi(QString* error) const
    {
        SolverSettings settings;
        settings.solverName = m_solverName->text().trimmed();
        settings.executablePath = m_starter->text().trimmed();
        settings.enginePath = m_engine->text().trimmed();
        settings.workingDirectory = m_workDir->text().trimmed();
        settings.inputFileName = m_inputFile->text().trimmed();
        settings.outputFileName = m_outputFile->text().trimmed();
        settings.analysisMethod = m_method->currentData().toString();
        settings.threads = m_threads->value();
        settings.timeoutSeconds = m_timeout->value();
        if (!parseNumber(m_period, settings.relaxationPeriod, QStringLiteral("动力松弛周期"), error) ||
            !parseNumber(m_relaxTime, settings.relaxationTime, QStringLiteral("动力松弛总时长"), error) ||
            !parseNumber(m_density, settings.density, QStringLiteral("材料密度"), error))
        {
            return SolverSettings();
        }
        return settings;
    }

    bool SolverPage::applySettingsToProject()
    {
        QString error;
        const SolverSettings settings = settingsFromUi(&error);
        if (!error.isEmpty())
        {
            setStatus(error, QStringLiteral("#a40000"));
            return false;
        }
        if (!sameSettings(settings, m_manager.project().solver))
        {
            m_manager.mutableProject().solver = settings;
            m_manager.markModified();
        }
        return true;
    }

    void SolverPage::browseStarter()
    {
        const QString path = QFileDialog::getOpenFileName(
            this, QStringLiteral("选择 OpenRadioss Starter 程序"), m_starter->text(),
            QStringLiteral("可执行文件 (*.exe);;所有文件 (*)"));
        if (!path.isEmpty())
            m_starter->setText(QDir::toNativeSeparators(path));
    }

    void SolverPage::browseEngine()
    {
        const QString path = QFileDialog::getOpenFileName(
            this, QStringLiteral("选择 OpenRadioss Engine 程序"), m_engine->text(),
            QStringLiteral("可执行文件 (*.exe);;所有文件 (*)"));
        if (!path.isEmpty())
            m_engine->setText(QDir::toNativeSeparators(path));
    }

    void SolverPage::browseWorkingDirectory()
    {
        const QString path = QFileDialog::getExistingDirectory(
            this, QStringLiteral("选择求解工作目录"), m_workDir->text());
        if (!path.isEmpty())
            m_workDir->setText(QDir::toNativeSeparators(path));
    }

    void SolverPage::autoDetect()
    {
        QString error;
        const SolverSettings settings = settingsFromUi(&error);
        if (!error.isEmpty())
        {
            setStatus(error, QStringLiteral("#a40000"));
            return;
        }
        QString starter;
        QString engine;
        if (!SolverService::resolveExecutables(settings, &starter, &engine, &error))
        {
            setStatus(error, QStringLiteral("#a40000"));
            return;
        }
        m_starter->setText(QDir::toNativeSeparators(starter));
        m_engine->setText(QDir::toNativeSeparators(engine));
        setStatus(QStringLiteral("已自动探测到求解器：%1").arg(QDir::toNativeSeparators(starter)),
                  QStringLiteral("#1b6e20"));
    }

    void SolverPage::checkInput()
    {
        QString error;
        const SolverSettings settings = settingsFromUi(&error);
        if (!error.isEmpty())
        {
            setStatus(error, QStringLiteral("#a40000"));
            return;
        }
        TASProject project = m_manager.project();
        project.solver = settings;
        const SolverValidationResult result = SolverInputValidator::validateAll(project);
        showValidation(result);
        setStatus(result.ok() ? QStringLiteral("输入检查通过。") : QStringLiteral("输入检查发现问题，请先修正。"),
                  result.ok() ? QStringLiteral("#1b6e20") : QStringLiteral("#a40000"));
    }

    void SolverPage::startSolve()
    {
        if (m_service->isRunning())
            return;
        if (!applySettingsToProject())
            return;
        const SolverValidationResult validation =
            SolverInputValidator::validateAll(m_manager.project());
        showValidation(validation);
        if (!validation.ok())
        {
            setStatus(QStringLiteral("输入检查未通过，未启动求解。"), QStringLiteral("#a40000"));
            return;
        }
        m_log->clear();
        m_resultLabel->clear();
        m_progress->setRange(0, 100);
        m_progress->setValue(0);
        setStatus(QStringLiteral("正在准备求解..."), QStringLiteral("#555555"));
        QString error;
        if (!m_service->start(&error))
        {
            setStatus(error, QStringLiteral("#a40000"));
        }
    }

    void SolverPage::cancelSolve()
    {
        m_service->cancel();
    }

    void SolverPage::setRunning(bool running)
    {
        m_settingsGroup->setEnabled(!running);
        m_analysisGroup->setEnabled(!running);
        m_detectButton->setEnabled(!running);
        m_checkButton->setEnabled(!running);
        m_runButton->setEnabled(!running);
        m_cancelButton->setEnabled(running);
        m_resultButton->setEnabled(!running &&
                                   (!m_manager.project().nodeResults.isEmpty() ||
                                    !m_manager.project().elementResults.isEmpty()));
        if (running)
        {
            m_progress->setRange(0, 0);
        }
        else
        {
            m_progress->setRange(0, 100);
        }
    }

    void SolverPage::setStatus(const QString& text, const QString& color)
    {
        m_status->setText(text);
        m_status->setStyleSheet(QStringLiteral("color: %1;").arg(color));
    }

    void SolverPage::onStateChanged(SolverService::State state)
    {
        setRunning(m_service->isRunning());
        switch (state)
        {
        case SolverService::State::Preparing:
            setStatus(QStringLiteral("正在准备输入文件与求解环境..."), QStringLiteral("#555555"));
            break;
        case SolverService::State::RunningStarter:
            setStatus(QStringLiteral("正在运行 OpenRadioss Starter..."), QStringLiteral("#555555"));
            break;
        case SolverService::State::RunningEngine:
            setStatus(QStringLiteral("正在运行 OpenRadioss Engine..."), QStringLiteral("#555555"));
            break;
        case SolverService::State::Parsing:
            setStatus(QStringLiteral("正在读取结果并计算杆件轴力..."), QStringLiteral("#555555"));
            break;
        case SolverService::State::Succeeded:
            m_progress->setRange(0, 100);
            m_progress->setValue(100);
            setStatus(QStringLiteral("求解完成。"), QStringLiteral("#1b6e20"));
            break;
        case SolverService::State::Failed:
            m_progress->setRange(0, 100);
            m_progress->setValue(0);
            setStatus(QStringLiteral("求解失败。"), QStringLiteral("#a40000"));
            break;
        case SolverService::State::Cancelled:
            m_progress->setRange(0, 100);
            m_progress->setValue(0);
            setStatus(QStringLiteral("求解已取消。"), QStringLiteral("#8a4b00"));
            break;
        case SolverService::State::Idle:
        default:
            break;
        }
    }

    void SolverPage::onFinished(bool success, const QString& message)
    {
        setRunning(false);
        m_resultLabel->setText(message);
        if (success)
        {
            m_progress->setRange(0, 100);
            m_progress->setValue(100);
            setStatus(message, QStringLiteral("#1b6e20"));
        }
        else
        {
            m_progress->setRange(0, 100);
            m_progress->setValue(0);
            setStatus(message, QStringLiteral("#a40000"));
        }
        refreshFromProject();
    }

    void SolverPage::onLogMessage(const QString& message)
    {
        if (message.isEmpty())
            return;
        m_log->moveCursor(QTextCursor::End);
        m_log->insertPlainText(message);
        m_log->moveCursor(QTextCursor::End);
        m_log->ensureCursorVisible();
    }
}
