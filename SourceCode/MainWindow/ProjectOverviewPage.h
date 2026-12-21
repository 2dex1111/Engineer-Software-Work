#pragma once

#include <QWidget>

#include "Common/TASProject.h"

class QLabel;

namespace TAS
{
    /**
     * @brief 主界面“工程概览”页面。展示当前工程、数据摘要和求解器配置。
     */
    class ProjectOverviewPage : public QWidget
    {
    public:
        explicit ProjectOverviewPage(QWidget* parent = nullptr);

        void updateFromProject(const TASProject& project, const QString& filePath, bool modified);

    private:
        QLabel* m_nameLabel = nullptr;
        QLabel* m_filePathLabel = nullptr;
        QLabel* m_descriptionLabel = nullptr;
        QLabel* m_unitSystemLabel = nullptr;
        QLabel* m_modifiedLabel = nullptr;
        QLabel* m_nodeCountLabel = nullptr;
        QLabel* m_elementCountLabel = nullptr;
        QLabel* m_loadCountLabel = nullptr;
        QLabel* m_boundaryCountLabel = nullptr;
        QLabel* m_nodeResultCountLabel = nullptr;
        QLabel* m_elementResultCountLabel = nullptr;
        QLabel* m_solverNameLabel = nullptr;
        QLabel* m_solverPathLabel = nullptr;
        QLabel* m_solverWorkingDirLabel = nullptr;
        QLabel* m_solverInputFileLabel = nullptr;
        QLabel* m_solverOutputFileLabel = nullptr;
    };
}
