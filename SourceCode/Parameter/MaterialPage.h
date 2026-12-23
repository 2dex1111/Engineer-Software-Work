#pragma once

#include <QWidget>

class QLabel;
class QPushButton;
class QTableWidget;

namespace TAS
{
    class ProjectManager;

    class MaterialPage final : public QWidget
    {
    public:
        explicit MaterialPage(ProjectManager* manager, QWidget* parent = nullptr);

    private:
        void refresh();
        void editSelection();
        void editNode();
        void invalidateResults();

        ProjectManager* m_manager;
        QTableWidget* m_table;
        QLabel* m_summary;
        QPushButton* m_edit;
        QTableWidget* m_nodes;
        QPushButton* m_editNode;
    };
}
