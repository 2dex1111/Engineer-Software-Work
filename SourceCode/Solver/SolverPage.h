#pragma once

#include "Solver/SolverService.h"

#include <QWidget>

class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QSpinBox;

namespace TAS
{
    class ProjectManager;

    /**
     * @brief 成员5求解设置页面。
     *
     * 展示并编辑 SolverSettings，检查输入，启动/取消求解，显示状态与日志，
     * 求解成功后可直接跳转到成员6的结果页面。
     */
    class SolverPage : public QWidget
    {
        Q_OBJECT
    public:
        explicit SolverPage(ProjectManager& manager, QWidget* parent = nullptr);
        ~SolverPage() override;

        SolverService* service() const { return m_service; }

    signals:
        void resultRequested();

    private slots:
        void refreshFromProject();
        void browseStarter();
        void browseEngine();
        void browseWorkingDirectory();
        void autoDetect();
        void checkInput();
        void startSolve();
        void cancelSolve();
        void onStateChanged(TAS::SolverService::State state);
        void onFinished(bool success, const QString& message);
        void onLogMessage(const QString& message);
        void updateAnalysisFields();

    private:
        void buildUi();
        void setRunning(bool running);
        void setStatus(const QString& text, const QString& color);
        void showValidation(const class SolverValidationResult& result);
        void updateSummary();
        bool applySettingsToProject();
        SolverSettings settingsFromUi(QString* error = nullptr) const;

        ProjectManager& m_manager;
        SolverService* m_service = nullptr;

        QGroupBox* m_settingsGroup = nullptr;
        QGroupBox* m_analysisGroup = nullptr;
        QLabel* m_summary = nullptr;
        QLabel* m_validation = nullptr;
        QLabel* m_status = nullptr;
        QLabel* m_resultLabel = nullptr;
        QLineEdit* m_solverName = nullptr;
        QLineEdit* m_starter = nullptr;
        QLineEdit* m_engine = nullptr;
        QLineEdit* m_workDir = nullptr;
        QLineEdit* m_inputFile = nullptr;
        QLineEdit* m_outputFile = nullptr;
        QComboBox* m_method = nullptr;
        QSpinBox* m_threads = nullptr;
        QSpinBox* m_timeout = nullptr;
        QLineEdit* m_period = nullptr;
        QLineEdit* m_relaxTime = nullptr;
        QLineEdit* m_density = nullptr;
        QPlainTextEdit* m_log = nullptr;
        QProgressBar* m_progress = nullptr;
        QPushButton* m_detectButton = nullptr;
        QPushButton* m_checkButton = nullptr;
        QPushButton* m_runButton = nullptr;
        QPushButton* m_cancelButton = nullptr;
        QPushButton* m_resultButton = nullptr;
    };
}
