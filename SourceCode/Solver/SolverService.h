#pragma once

#include "Common/TASProject.h"

#include <QByteArray>
#include <QFile>
#include <QElapsedTimer>
#include <QObject>
#include <QProcess>

class QTimer;

namespace TAS
{
    class ProjectManager;

    /**
     * @brief 求解任务编排：校验 → 生成输入 → Starter → Engine → 解析 → 回填结果。
     *
     * 使用异步 QProcess，不阻塞界面；通过 stateChanged/logMessage/finished 汇报状态。
     * 求解参数全部来自 TASProject::solver；运行环境由可执行文件位置自动探测，
     * 也支持继承用户已设置的 RAD_CFG_PATH/RAD_H3D_PATH。
     */
    class SolverService : public QObject
    {
        Q_OBJECT
    public:
        enum class State
        {
            Idle,
            Preparing,
            RunningStarter,
            RunningEngine,
            Parsing,
            Succeeded,
            Failed,
            Cancelled
        };
        Q_ENUM(State)

        explicit SolverService(ProjectManager& manager, QObject* parent = nullptr);
        ~SolverService() override;

        State state() const { return m_state; }
        bool isRunning() const;
        QString lastError() const { return m_lastError; }
        QString lastLogFile() const { return m_lastLogFile; }
        QString lastStructuredLogFile() const { return m_lastStructuredLogFile; }
        QString lastResultFile() const { return m_lastResultFile; }
        QString workingDirectory() const { return m_workingDirectory; }
        QString runRoot() const { return m_runRoot; }

        bool start(QString* error = nullptr);
        void cancel();

        static bool resolveExecutables(const SolverSettings& settings, QString* starter,
                                       QString* engine, QString* error = nullptr);
        static QString resolveWorkingDirectory(ProjectManager& manager, const SolverSettings& settings);

    signals:
        void stateChanged(TAS::SolverService::State state);
        void logMessage(const QString& message);
        void finished(bool success, const QString& message);

    private slots:
        void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
        void onProcessReadyRead();
        void onProcessError(QProcess::ProcessError error);
        void onTimeout();

    private:
        void setState(State state);
        void appendLog(const QString& text);
        void appendLogLine(const QString& line);
        bool startStage(const QString& program, const QString& inputFileName);
        void cleanupProcess();
        bool removeOldOutputs(QString* error);
        bool checkListing(const QString& listingPath, QString* error) const;
        QString listingTail(const QString& listingPath, int maxChars = 3000) const;
        void complete(bool success, State terminalState, const QString& message);
        void fail(const QString& message);

        ProjectManager& m_manager;
        State m_state = State::Idle;
        QProcess* m_process = nullptr;
        QTimer* m_timeout = nullptr;
        QFile m_logFile;
        QString m_starterPath;
        QString m_enginePath;
        QString m_workingDirectory;
        QString m_runRoot;
        QString m_starterFile;
        QString m_engineFile;
        QString m_currentStage;
        QString m_lastError;
        QString m_lastLogFile;
        QString m_lastStructuredLogFile;
        QString m_lastResultFile;
        QString m_commandSummary;
        QByteArray m_processOutput;
        QElapsedTimer m_elapsedTimer;
        int m_lastExitCode = -1;
        bool m_lastNormalExit = false;
        bool m_finishedEmitted = false;
        bool m_cancelRequested = false;
        bool m_timedOut = false;
    };
}
