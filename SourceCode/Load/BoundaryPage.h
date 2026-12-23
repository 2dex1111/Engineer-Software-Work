#pragma once

#include "Load/LoadConditionService.h"
#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;

namespace TAS
{
    class BoundaryPage : public QWidget
    {
    public:
        explicit BoundaryPage(ProjectManager& manager, QWidget* parent = nullptr);
    private:
        void refresh();
        void selectRow();
        void apply(int row);
        ProjectManager& m_manager;
        LoadConditionService m_service;
        QComboBox *m_node, *m_preset;
        QTableWidget* m_table;
        QLabel* m_status;
        QPushButton *m_add, *m_edit, *m_delete;
    };
}
