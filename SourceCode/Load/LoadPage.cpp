#include "Load/LoadPage.h"
#include "Load/LoadMath.h"
#include "Common/ProjectManager.h"

#include <QComboBox>
#include <QFormLayout>
#include <QFont>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>
#include <cmath>

namespace TAS
{
    namespace
    {
        QString number(double value)
        {
            return QString::number(value, 'g', 17);
        }

        bool parseNumber(const QLineEdit* field, double& value)
        {
            bool ok = false;
            QLocale locale = QLocale::c();
            locale.setNumberOptions(QLocale::RejectGroupSeparator);
            value = locale.toDouble(field->text().trimmed(), &ok);
            return ok && std::isfinite(value);
        }
    }

    LoadPage::LoadPage(ProjectManager& manager, QWidget* parent)
        : QWidget(parent), m_manager(manager), m_service(manager)
    {
        setObjectName(QStringLiteral("loadPage"));
        auto* layout = new QVBoxLayout(this);
        auto* title = new QLabel(QStringLiteral("节点荷载与工况"));
        QFont font = title->font(); font.setPointSize(font.pointSize() + 4); font.setBold(true);
        title->setFont(font);
        layout->addWidget(title);
        m_units = new QLabel;
        m_units->setWordWrap(true);
        layout->addWidget(m_units);

        auto* cases = new QHBoxLayout;
        cases->addWidget(new QLabel(QStringLiteral("当前荷载工况")));
        m_cases = new QComboBox; m_cases->setObjectName(QStringLiteral("loadCaseCombo"));
        cases->addWidget(m_cases, 1);
        auto* addCase = new QPushButton(QStringLiteral("新建工况"));
        auto* rename = new QPushButton(QStringLiteral("重命名"));
        m_deleteCase = new QPushButton(QStringLiteral("删除工况"));
        cases->addWidget(addCase); cases->addWidget(rename); cases->addWidget(m_deleteCase);
        layout->addLayout(cases);

        m_table = new QTableWidget;
        m_table->setObjectName(QStringLiteral("loadTable"));
        m_table->setColumnCount(5);
        m_table->setHorizontalHeaderLabels({QStringLiteral("节点"), QStringLiteral("Fx"), QStringLiteral("Fy"),
                                            QStringLiteral("合力大小"), QStringLiteral("方向（°）")});
        m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        m_table->verticalHeader()->setVisible(false);
        m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_table->setSelectionMode(QAbstractItemView::SingleSelection);
        m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(m_table, 1);

        auto* formBox = new QGroupBox(QStringLiteral("输入荷载（每个节点一条合力）"));
        auto* form = new QFormLayout(formBox);
        m_node = new QComboBox; m_node->setObjectName(QStringLiteral("loadNodeCombo"));
        m_mode = new QComboBox; m_mode->setObjectName(QStringLiteral("loadInputMode"));
        m_mode->addItems({QStringLiteral("Fx / Fy 分量"), QStringLiteral("大小 / 方向角")});
        m_first = new QLineEdit(QStringLiteral("0")); m_first->setObjectName(QStringLiteral("loadFirstValue"));
        m_second = new QLineEdit(QStringLiteral("0")); m_second->setObjectName(QStringLiteral("loadSecondValue"));
        m_firstLabel = new QLabel; m_secondLabel = new QLabel;
        form->addRow(QStringLiteral("节点"), m_node);
        form->addRow(QStringLiteral("输入方式"), m_mode);
        form->addRow(m_firstLabel, m_first);
        form->addRow(m_secondLabel, m_second);
        layout->addWidget(formBox);

        auto* actions = new QHBoxLayout;
        m_add = new QPushButton(QStringLiteral("添加荷载")); m_add->setObjectName(QStringLiteral("addLoad"));
        m_edit = new QPushButton(QStringLiteral("更新选中荷载")); m_edit->setObjectName(QStringLiteral("editLoad"));
        m_delete = new QPushButton(QStringLiteral("删除选中荷载")); m_delete->setObjectName(QStringLiteral("deleteLoad"));
        auto* check = new QPushButton(QStringLiteral("检查全部工况"));
        actions->addWidget(m_add); actions->addWidget(m_edit); actions->addWidget(m_delete);
        actions->addStretch(); actions->addWidget(check);
        layout->addLayout(actions);
        m_status = new QLabel;
        m_status->setObjectName(QStringLiteral("loadStatus"));
        m_status->setWordWrap(true);
        layout->addWidget(m_status);

        connect(&manager, &ProjectManager::projectChanged, this, [this]{ refresh(); });
        connect(m_table, &QTableWidget::itemSelectionChanged, this, [this]{ selectRow(); });
        connect(m_table, &QTableWidget::currentCellChanged, this, [this]{ selectRow(); });
        connect(m_mode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]{ updateMode(); selectRow(); });
        connect(m_cases, &QComboBox::currentTextChanged, this, [this](const QString& name) {
            QString error;
            if (!m_service.switchCase(name, &error)) showError(error);
        });
        connect(addCase, &QPushButton::clicked, this, [this]{ createCase(); });
        connect(rename, &QPushButton::clicked, this, [this]{ renameCase(); });
        connect(m_deleteCase, &QPushButton::clicked, this, [this]{ deleteCase(); });
        connect(m_add, &QPushButton::clicked, this, [this]{ apply(-1); });
        connect(m_edit, &QPushButton::clicked, this, [this]{ apply(m_table->currentRow()); });
        connect(m_delete, &QPushButton::clicked, this, [this]{
            QString error;
            if (!m_service.removeLoad(m_table->currentRow(), &error)) showError(error);
        });
        connect(check, &QPushButton::clicked, this, [this]{
            const auto errors = LoadConditionService::validateAllCases(m_manager.project());
            QMessageBox::information(this, QStringLiteral("全部工况检查"),
                errors.isEmpty() ? QStringLiteral("荷载和支座基本检查通过；仍需求解前全模型/刚度检查。")
                                 : errors.join(QLatin1Char('\n')));
        });
        updateMode();
        refresh();
    }

    void LoadPage::updateMode()
    {
        const bool polar = m_mode->currentIndex() == 1;
        m_firstLabel->setText(polar ? QStringLiteral("荷载大小") : QStringLiteral("Fx（全局 X）"));
        m_secondLabel->setText(polar ? QStringLiteral("方向角（°，逆时针）") : QStringLiteral("Fy（全局 Y）"));
        if (m_table->currentRow() < 0)
        {
            m_first->setText(QStringLiteral("0"));
            m_second->setText(QStringLiteral("0"));
        }
    }

    void LoadPage::refresh()
    {
        const auto& p = m_manager.project();
        const QSignalBlocker caseBlock(m_cases), tableBlock(m_table);
        const int selectedNode = m_node->currentData().toInt();
        m_cases->clear();
        m_cases->addItems(LoadConditionService::caseNames(p));
        m_cases->setCurrentIndex(0);
        m_deleteCase->setEnabled(!p.inactiveLoadCases.isEmpty());
        m_units->setText(QStringLiteral("工程单位：%1；Fx 向右为正，Fy 向上为正；角度从 +X 逆时针计。").arg(p.unitSystem));
        m_node->clear();
        for (const auto& node : p.nodes)
            m_node->addItem(QString::number(node.id), node.id);
        const int nodeIndex = m_node->findData(selectedNode);
        if (nodeIndex >= 0) m_node->setCurrentIndex(nodeIndex);

        m_table->clearContents();
        m_table->setRowCount(p.loads.size());
        for (int i = 0; i < p.loads.size(); ++i)
        {
            const auto& l = p.loads[i];
            const QStringList cells{QString::number(l.nodeId), number(l.fx), number(l.fy),
                number(std::hypot(l.fx, l.fy)), number(std::atan2(l.fy, l.fx)*180.0/std::acos(-1.0))};
            for (int column = 0; column < cells.size(); ++column)
                m_table->setItem(i, column, new QTableWidgetItem(cells[column]));
        }
        m_table->clearSelection(); m_table->setCurrentCell(-1, -1);
        m_add->setEnabled(m_node->count() > 0);
        m_first->setText(QStringLiteral("0"));
        m_second->setText(QStringLiteral("0"));
        selectRow();
        const auto errors = LoadConditionService::validateLoads(p, p.loads);
        m_status->setText(!errors.isEmpty() ? errors.join(QLatin1Char('\n')) :
            p.nodes.isEmpty() ? QStringLiteral("请先在模型管理中创建或打开含节点的工程。") :
            p.loads.isEmpty() ? QStringLiteral("当前工况暂无节点荷载。") :
            QStringLiteral("当前工况荷载检查通过。"));
    }

    void LoadPage::selectRow()
    {
        const int row = m_table->currentRow();
        const auto& loads = m_manager.project().loads;
        const bool selected = row >= 0 && row < loads.size() && !m_table->selectedItems().isEmpty();
        m_edit->setEnabled(selected && m_node->count() > 0);
        m_delete->setEnabled(selected);
        if (!selected) return;
        const auto& l = loads[row];
        m_node->setCurrentIndex(m_node->findData(l.nodeId));
        if (m_mode->currentIndex() == 1)
        {
            m_first->setText(number(std::hypot(l.fx, l.fy)));
            m_second->setText(number(std::atan2(l.fy, l.fx)*180.0/std::acos(-1.0)));
        }
        else
        {
            m_first->setText(number(l.fx));
            m_second->setText(number(l.fy));
        }
    }

    void LoadPage::apply(int row)
    {
        double first, second;
        if (m_node->currentIndex() < 0 || !parseNumber(m_first, first) || !parseNumber(m_second, second))
        {
            showError(QStringLiteral("请选择有效节点并输入有限数值（小数点使用 .）。"));
            return;
        }
        Load load{m_node->currentData().toInt(), first, second};
        if (m_mode->currentIndex() == 1 && !LoadMath::fromPolar(first, second, load.fx, load.fy))
        {
            showError(QStringLiteral("荷载大小必须为正有限数，方向角必须为有限数。"));
            return;
        }
        QString error;
        if (!m_service.setLoad(row, load, &error)) showError(error);
    }

    void LoadPage::createCase()
    {
        bool ok = false;
        const QString name = QInputDialog::getText(this, QStringLiteral("新建工况"),
            QStringLiteral("工况名称（创建后为空工况）"), QLineEdit::Normal, QString(), &ok);
        QString error;
        if (ok && !m_service.createCase(name, &error)) showError(error);
    }

    void LoadPage::renameCase()
    {
        bool ok = false;
        const QString name = QInputDialog::getText(this, QStringLiteral("重命名工况"), QStringLiteral("新名称"),
            QLineEdit::Normal, m_manager.project().activeLoadCaseName, &ok);
        QString error;
        if (ok && !m_service.renameActiveCase(name, &error)) showError(error);
    }

    void LoadPage::deleteCase()
    {
        if (QMessageBox::question(this, QStringLiteral("删除工况"),
            QStringLiteral("确定删除当前工况及其全部节点荷载？")) != QMessageBox::Yes) return;
        QString error;
        if (!m_service.removeActiveCase(&error)) showError(error);
    }

    void LoadPage::showError(const QString& message)
    {
        QMessageBox::warning(this, QStringLiteral("荷载设置"), message);
    }
}
