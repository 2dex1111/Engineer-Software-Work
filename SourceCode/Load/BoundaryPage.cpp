#include "Load/BoundaryPage.h"
#include "Common/ProjectManager.h"

#include <QComboBox>
#include <QFormLayout>
#include <QFont>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

namespace TAS
{
    BoundaryPage::BoundaryPage(ProjectManager& manager, QWidget* parent)
        : QWidget(parent), m_manager(manager), m_service(manager)
    {
        setObjectName(QStringLiteral("boundaryPage"));
        auto* layout = new QVBoxLayout(this);
        auto* title = new QLabel(QStringLiteral("支座约束"));
        QFont font = title->font(); font.setPointSize(font.pointSize()+4); font.setBold(true);
        title->setFont(font);
        layout->addWidget(title);
        auto* info = new QLabel(QStringLiteral("二维桁架仅有 X、Y 平动自由度。支座约束由所有荷载工况共享；完全自由的节点不需要约束记录。"));
        info->setWordWrap(true);
        layout->addWidget(info);

        m_table = new QTableWidget;
        m_table->setObjectName(QStringLiteral("boundaryTable"));
        m_table->setColumnCount(4);
        m_table->setHorizontalHeaderLabels({QStringLiteral("节点"), QStringLiteral("X 平动"), QStringLiteral("Y 平动"), QStringLiteral("支座类型")});
        m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        m_table->verticalHeader()->setVisible(false);
        m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_table->setSelectionMode(QAbstractItemView::SingleSelection);
        m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(m_table, 1);

        auto* form = new QFormLayout;
        m_node = new QComboBox; m_node->setObjectName(QStringLiteral("boundaryNodeCombo"));
        m_preset = new QComboBox; m_preset->setObjectName(QStringLiteral("boundaryPreset"));
        m_preset->addItem(QStringLiteral("铰支座（固定 X、Y）"), 3);
        m_preset->addItem(QStringLiteral("滚动支座（固定 Y，X 自由）"), 2);
        m_preset->addItem(QStringLiteral("滚动支座（固定 X，Y 自由）"), 1);
        form->addRow(QStringLiteral("节点"), m_node);
        form->addRow(QStringLiteral("支座类型 / 自由度"), m_preset);
        layout->addLayout(form);

        auto* actions = new QHBoxLayout;
        m_add = new QPushButton(QStringLiteral("添加约束")); m_add->setObjectName(QStringLiteral("addBoundary"));
        m_edit = new QPushButton(QStringLiteral("更新选中约束")); m_edit->setObjectName(QStringLiteral("editBoundary"));
        m_delete = new QPushButton(QStringLiteral("删除选中约束")); m_delete->setObjectName(QStringLiteral("deleteBoundary"));
        actions->addWidget(m_add); actions->addWidget(m_edit); actions->addWidget(m_delete); actions->addStretch();
        layout->addLayout(actions);
        m_status = new QLabel;
        m_status->setObjectName(QStringLiteral("boundaryStatus"));
        m_status->setWordWrap(true);
        layout->addWidget(m_status);

        connect(&manager, &ProjectManager::projectChanged, this, [this]{ refresh(); });
        connect(m_table, &QTableWidget::itemSelectionChanged, this, [this]{ selectRow(); });
        connect(m_table, &QTableWidget::currentCellChanged, this, [this]{ selectRow(); });
        connect(m_add, &QPushButton::clicked, this, [this]{ apply(-1); });
        connect(m_edit, &QPushButton::clicked, this, [this]{ apply(m_table->currentRow()); });
        connect(m_delete, &QPushButton::clicked, this, [this]{
            QString error;
            if (!m_service.removeBoundary(m_table->currentRow(), &error))
                QMessageBox::warning(this, QStringLiteral("支座约束"), error);
        });
        refresh();
    }

    void BoundaryPage::refresh()
    {
        const auto& p = m_manager.project();
        const QSignalBlocker block(m_table);
        const int previous = m_node->currentData().toInt();
        m_node->clear();
        for (const auto& n : p.nodes) m_node->addItem(QString::number(n.id), n.id);
        const int index = m_node->findData(previous);
        if (index >= 0) m_node->setCurrentIndex(index);
        m_table->clearContents();
        m_table->setRowCount(p.boundaryConditions.size());
        for (int i = 0; i < p.boundaryConditions.size(); ++i)
        {
            const auto& bc = p.boundaryConditions[i];
            const QStringList cells{QString::number(bc.nodeId),
                bc.fixX ? QStringLiteral("固定") : QStringLiteral("自由"),
                bc.fixY ? QStringLiteral("固定") : QStringLiteral("自由"),
                bc.fixX && bc.fixY ? QStringLiteral("铰支座") :
                bc.fixX ? QStringLiteral("X 向约束") :
                bc.fixY ? QStringLiteral("Y 向约束") : QStringLiteral("无有效约束")};
            for (int c = 0; c < cells.size(); ++c)
                m_table->setItem(i, c, new QTableWidgetItem(cells[c]));
        }
        m_table->clearSelection(); m_table->setCurrentCell(-1, -1);
        m_add->setEnabled(m_node->count() > 0);
        selectRow();
        const auto errors = LoadConditionService::validateBoundaries(p);
        m_status->setText(errors.isEmpty() ?
            QStringLiteral("支座刚体自由度基本检查通过；未验证内部机构或刚度矩阵。") :
            errors.join(QLatin1Char('\n')));
    }

    void BoundaryPage::selectRow()
    {
        const int row = m_table->currentRow();
        const auto& values = m_manager.project().boundaryConditions;
        const bool selected = row >= 0 && row < values.size() && !m_table->selectedItems().isEmpty();
        m_edit->setEnabled(selected && m_node->count() > 0);
        m_delete->setEnabled(selected);
        if (!selected) return;
        const auto& bc = values[row];
        m_node->setCurrentIndex(m_node->findData(bc.nodeId));
        m_preset->setCurrentIndex(m_preset->findData((bc.fixX ? 1 : 0) | (bc.fixY ? 2 : 0)));
    }

    void BoundaryPage::apply(int row)
    {
        if (m_node->currentIndex() < 0 || m_preset->currentIndex() < 0)
        {
            QMessageBox::warning(this, QStringLiteral("支座约束"), QStringLiteral("请选择节点和支座类型。"));
            return;
        }
        const int mask = m_preset->currentData().toInt();
        QString error;
        if (!m_service.setBoundary(row, {m_node->currentData().toInt(), bool(mask&1), bool(mask&2)}, &error))
            QMessageBox::warning(this, QStringLiteral("支座约束"), error);
    }
}
