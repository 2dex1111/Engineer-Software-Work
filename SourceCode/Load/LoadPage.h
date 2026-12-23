#pragma once

#include "Load/LoadConditionService.h"
#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

namespace TAS
{
    class LoadPage : public QWidget
    {
    public:
        explicit LoadPage(ProjectManager& manager, QWidget* parent = nullptr);
    private:
        void refresh();
        void selectRow();
        void updateMode();
        void apply(int row);
        void createCase();
        void renameCase();
        void deleteCase();
        void showError(const QString& message);
        ProjectManager& m_manager;
        LoadConditionService m_service;
        QComboBox *m_cases, *m_node, *m_mode;
        QLineEdit *m_first, *m_second;
        QLabel *m_units, *m_firstLabel, *m_secondLabel, *m_status;
        QTableWidget* m_table;
        QPushButton *m_add, *m_edit, *m_delete, *m_deleteCase;
    };
}
