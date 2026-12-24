#pragma once

#include <QWidget>
#include <optional>

class QLabel;
class QPushButton;
class QTableWidget;

namespace TAS
{
    class ProjectManager;
    class ParameterDocument;

    class MaterialPage final : public QWidget
    {
    public:
        // 嵌入模式借用主窗口的工程管理器，独立模式使用文档自己的管理器。
        explicit MaterialPage(ProjectManager& manager, QWidget* parent = nullptr);
        explicit MaterialPage(ParameterDocument* document, QWidget* parent = nullptr);

    private:
        MaterialPage(ProjectManager& manager, ParameterDocument* document, QWidget* parent);
        std::optional<double> poisson(int row) const;
        void refresh();
        void editSelection();
        void editNode();
        void invalidateResults();

        ParameterDocument* m_document;
        ProjectManager* m_manager;
        QTableWidget* m_table;
        QLabel* m_summary;
        QPushButton* m_edit;
        QTableWidget* m_nodes;
        QPushButton* m_editNode;
    };
}
