#include "Parameter/MaterialPage.h"
#include "Parameter/ParameterValidation.h"
#include "Parameter/ParameterDocument.h"

#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QTableWidget>
#include <QTabWidget>
#include <QVBoxLayout>
#include <functional>

namespace
{
    QString number(double value)
    {
        return QLocale::c().toString(value, 'g', QLocale::FloatingPointShortest);
    }

    QStringList parameterLabels(const QString& units)
    {
        if (units == "mm-N-MPa")
            return {"弹性模量 E (MPa)", "截面面积 A (mm²)", "X (mm)", "Y (mm)"};
        if (units == "m-N-Pa")
            return {"弹性模量 E (Pa)", "截面面积 A (m²)", "X (m)", "Y (m)"};
        return {"弹性模量 E", "截面面积 A", "X", "Y"};
    }

    void fillRow(QTableWidget* table, int row, const QStringList& cells, bool invalid = false)
    {
        for (int col = 0; col < cells.size(); ++col)
        {
            auto* item = new QTableWidgetItem(cells[col]);
            item->setTextAlignment(Qt::AlignCenter);
            item->setToolTip(cells[col]);
            if (col == cells.size() - 1 && invalid) item->setForeground(QColor("#b93815"));
            table->setItem(row, col, item);
        }
    }

    class ParameterDialog : public QDialog
    {
    public:
        ParameterDialog(TAS::ProjectManager* manager, QWidget* parent, const QString& title)
            : QDialog(parent), form(new QFormLayout(this)), error(new QLabel(this)),
              project(manager->project())
        {
            setWindowTitle(title);
            setMinimumWidth(410);
            form->setContentsMargins(20, 18, 20, 18);
            form->setSpacing(12);
            // 工程切换或模型刷新后旧行号不再可靠。
            connect(manager, &TAS::ProjectManager::projectChanged, this, &QDialog::reject);
        }

        QLineEdit* input(const QString& name, const QString& label, const QString& value)
        {
            auto* line = new QLineEdit(value, this);
            line->setObjectName(name);
            line->setClearButtonEnabled(true);
            form->addRow(label, line);
            return line;
        }

        bool invalid(QLineEdit* editor, const QString& message)
        {
            error->setText(message);
            error->show();
            form->activate();
            adjustSize();
            editor->setFocus();
            editor->selectAll();
            return false;
        }

        bool confirm(const std::function<bool()>& validate)
        {
            if (!project.nodeResults.isEmpty() || !project.elementResults.isEmpty())
                form->addRow(new QLabel("修改参数将清除当前工程中的旧求解结果。"));
            error->setObjectName("parameterError");
            error->setStyleSheet("color: #b93815;");
            form->addRow(error);
            error->hide();
            auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
            buttons->button(QDialogButtonBox::Ok)->setText("确定");
            buttons->button(QDialogButtonBox::Cancel)->setText("取消");
            form->addRow(buttons);
            connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
            connect(buttons, &QDialogButtonBox::accepted, this, [this, validate] {
                if (validate()) accept();
            });
            return exec() == Accepted;
        }

        QFormLayout* form;

    private:
        QLabel* error;
        const TAS::TASProject& project;
    };
}

namespace TAS
{
    using namespace ParameterValidation;

    MaterialPage::MaterialPage(ProjectManager& manager, QWidget* parent)
        : MaterialPage(manager, nullptr, parent)
    {
    }

    MaterialPage::MaterialPage(ParameterDocument* document, QWidget* parent)
        : MaterialPage(*document->manager(), document, parent)
    {
    }

    MaterialPage::MaterialPage(ProjectManager& manager, ParameterDocument* document, QWidget* parent)
        : QWidget(parent), m_document(document), m_manager(&manager), m_table(new QTableWidget(this)),
          m_summary(new QLabel(this)), m_edit(new QPushButton("编辑所选杆件", this)),
          m_nodes(new QTableWidget(this)), m_editNode(new QPushButton("编辑节点坐标", this))
    {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(20, 18, 20, 18);
        layout->setSpacing(12);
        auto* title = new QLabel("材料与截面", this);
        title->setStyleSheet("font-size: 20px; font-weight: bold;");
        layout->addWidget(title);
        m_summary->setTextFormat(Qt::PlainText);
        layout->addWidget(m_summary);

        auto* tabs = new QTabWidget(this);
        tabs->setObjectName("parameterTabs");
        layout->addWidget(tabs);
        auto addTab = [&](const QString& label, QTableWidget* table, QPushButton* edit,
                          const QString& hint, bool multi) {
            auto* tab = new QWidget(tabs);
            auto* content = new QVBoxLayout(tab);
            tabs->addTab(tab, label);
            table->verticalHeader()->hide();
            table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
            table->setSelectionBehavior(QAbstractItemView::SelectRows);
            table->setSelectionMode(multi ? QAbstractItemView::ExtendedSelection
                                          : QAbstractItemView::SingleSelection);
            table->setEditTriggers(QAbstractItemView::NoEditTriggers);
            table->setAlternatingRowColors(true);
            content->addWidget(table);
            auto* actions = new QHBoxLayout();
            actions->addWidget(new QLabel(hint, tab));
            actions->addStretch();
            if (multi)
            {
                auto* all = new QPushButton("全选", tab);
                actions->addWidget(all);
                connect(all, &QPushButton::clicked, table, &QTableWidget::selectAll);
            }
            actions->addWidget(edit);
            content->addLayout(actions);
            connect(table, &QTableWidget::itemSelectionChanged, this, [table, edit] {
                edit->setEnabled(table->selectionModel()->hasSelection());
            });
            connect(table, &QTableWidget::cellDoubleClicked, edit, &QPushButton::click);
        };
        m_table->setObjectName("materialTable");
        m_table->setColumnCount(6);
        m_edit->setObjectName("editMaterial");
        addTab("杆件参数", m_table, m_edit, "双击编辑，按 Ctrl 或 Shift 可多选。", true);
        m_nodes->setObjectName("nodeParameterTable");
        m_nodes->setColumnCount(3);
        m_editNode->setObjectName("editNodeCoordinates");
        addTab("节点坐标", m_nodes, m_editNode, "双击修改坐标，节点编号和杆件连接保持不变。", false);

        connect(m_edit, &QPushButton::clicked, this, &MaterialPage::editSelection);
        connect(m_editNode, &QPushButton::clicked, this, &MaterialPage::editNode);
        connect(m_manager, &ProjectManager::projectChanged, this, &MaterialPage::refresh);
        refresh();
    }

    std::optional<double> MaterialPage::poisson(int row) const
    {
        // 公共 Element 暂无 nu，不能把独立文档的行号映射用于可切换的主工程。
        return m_document ? m_document->poisson(row) : std::nullopt;
    }

    void MaterialPage::refresh()
    {
        const auto& project = m_manager->project();
        const auto labels = parameterLabels(project.unitSystem);
        m_table->setHorizontalHeaderLabels({"杆件编号", "起点 → 终点", labels[0], labels[1], "泊松比 ν", "状态"});
        m_table->clearSelection();
        m_edit->setEnabled(false);
        m_table->setRowCount(project.elements.size());
        int invalid = 0;
        for (int row = 0; row < project.elements.size(); ++row)
        {
            const auto& e = project.elements[row];
            const auto nu = poisson(row);
            QStringList issues;
            if (!positive(e.E)) issues << "E";
            if (!positive(e.A)) issues << "A";
            if (!validPoisson(nu)) issues << "ν";
            if (!issues.isEmpty()) ++invalid;
            fillRow(m_table, row, {QString::number(e.id), QString("%1 → %2").arg(e.node1).arg(e.node2),
                                   number(e.E), number(e.A), nu ? number(*nu) : QString(m_document ? "未设置" : "暂不支持"),
                                   issues.isEmpty() ? QString("有效") : issues.join("、") + " 无效"},
                    !issues.isEmpty());
        }

        m_nodes->setHorizontalHeaderLabels({"节点编号", labels[2], labels[3]});
        m_nodes->clearSelection();
        m_editNode->setEnabled(false);
        m_nodes->setRowCount(project.nodes.size());
        for (int row = 0; row < project.nodes.size(); ++row)
        {
            const auto& node = project.nodes[row];
            fillRow(m_nodes, row, {QString::number(node.id), number(node.x), number(node.y)});
        }
        m_summary->setText(project.elements.isEmpty() && project.nodes.isEmpty()
            ? QString(m_document ? "请点击“打开工程”，选择已有节点和杆件的 .tasproj 文件。"
                                 : "请先打开工程或在工程模型页面导入节点和杆件。")
            : QString("单位制 %1    ·    %2 个节点    ·    %3 根杆件    ·    %4 根杆件需要修正")
                .arg(project.unitSystem).arg(project.nodes.size()).arg(project.elements.size()).arg(invalid));
    }

    void MaterialPage::editSelection()
    {
        const auto rows = m_table->selectionModel()->selectedRows();
        if (rows.isEmpty()) return;
        const auto& project = m_manager->project();
        const auto& elements = project.elements;
        const auto labels = parameterLabels(project.unitSystem);
        const auto& first = elements[rows.first().row()];
        ParameterDialog dialog(m_manager, this, "编辑材料与截面");
        dialog.form->addRow(new QLabel(rows.size() == 1 ? QString("杆件 %1").arg(first.id)
                                                         : QString("批量编辑 %1 根杆件").arg(rows.size())));

        struct Field { QLineEdit* input; bool mixed; };
        auto field = [&](auto get, const QString& name, const QString& label) {
            const std::optional<double> value = get(rows.first().row());
            auto* editor = dialog.input(name, label, value ? number(*value) : QString());
            for (const auto& index : rows)
            {
                if (get(index.row()) != value)
                {
                    editor->clear();
                    editor->setPlaceholderText("多个值，留空保留各杆件原值");
                    return Field{editor, true};
                }
            }
            return Field{editor, false};
        };
        const auto modulus = field([&](int r) { return elements[r].E; }, "modulus", labels[0]);
        const auto area = field([&](int r) { return elements[r].A; }, "area", labels[1]);
        const auto ratio = field([&](int r) { return poisson(r); }, "poisson", "泊松比 ν");
        QCheckBox* clearPoisson = nullptr;
        if (!m_document)
        {
            ratio.input->setEnabled(false);
            ratio.input->setPlaceholderText("当前主工程暂不保存泊松比");
        }
        else if (ratio.mixed)
        {
            clearPoisson = new QCheckBox("清除所选杆件的泊松比", &dialog);
            clearPoisson->setObjectName("clearPoisson");
            dialog.form->addRow(clearPoisson);
            connect(clearPoisson, &QCheckBox::toggled, ratio.input, &QLineEdit::setDisabled);
        }
        else
        {
            ratio.input->setPlaceholderText("留空表示未设置");
        }
        dialog.form->addRow(new QLabel(m_document
            ? "E、A 须大于 0，可用科学计数法。\n−1 < ν < 0.5，理想桁架轴向刚度不使用 ν。"
            : "E、A 须大于 0，可用科学计数法。\n理想桁架轴向刚度不使用 ν。"));

        struct Change { Element element; std::optional<double> nu; };
        QVector<Change> changes;
        const bool accepted = dialog.confirm([&] {
            changes.clear();
            for (const auto& index : rows)
            {
                Element e = elements[index.row()];
                auto read = [&](Field field, double& value, const QString& label) {
                    auto* editor = field.input;
                    bool ok = true;
                    if (!editor->text().trimmed().isEmpty() || !field.mixed)
                        value = editor->text().toDouble(&ok);
                    if (ok && positive(value)) return true;
                    return dialog.invalid(editor, QString("杆件 %1 的%2 必须是有限正数。")
                                                       .arg(e.id).arg(label));
                };
                if (!read(modulus, e.E, labels[0]) || !read(area, e.A, labels[1])) return false;

                auto nu = poisson(index.row());
                if (m_document)
                {
                    const auto text = ratio.input->text().trimmed();
                    bool ok = true;
                    if ((clearPoisson && clearPoisson->isChecked()) || (!ratio.mixed && text.isEmpty()))
                        nu.reset();
                    else if (!text.isEmpty())
                        nu = text.toDouble(&ok);
                    if (!ok || !validPoisson(nu))
                        return dialog.invalid(ratio.input, QString("杆件 %1 的泊松比必须满足 −1 < ν < 0.5。").arg(e.id));
                }
                changes.append(Change{e, nu});
            }
            return true;
        });
        if (!accepted) return;

        auto& target = m_manager->mutableProject();
        bool changed = false;
        for (int i = 0; i < rows.size(); ++i)
        {
            auto& e = target.elements[rows[i].row()];
            const auto& next = changes[i].element;
            if (e.E == next.E && e.A == next.A && poisson(rows[i].row()) == changes[i].nu) continue;
            e.E = next.E;
            e.A = next.A;
            if (m_document) m_document->setPoisson(rows[i].row(), changes[i].nu);
            changed = true;
        }
        if (changed) invalidateResults();
    }

    void MaterialPage::editNode()
    {
        const auto selected = m_nodes->selectionModel()->selectedRows();
        if (selected.size() != 1) return;
        const int row = selected.first().row();
        const auto& project = m_manager->project();
        const auto labels = parameterLabels(project.unitSystem);
        Node next = project.nodes[row];
        ParameterDialog dialog(m_manager, this, QString("编辑节点 %1 的坐标").arg(next.id));
        auto* x = dialog.input("nodeX", labels[2], number(next.x));
        auto* y = dialog.input("nodeY", labels[3], number(next.y));
        dialog.form->addRow(new QLabel("坐标可为负数或 0，支持科学计数法。"));
        const bool accepted = dialog.confirm([&] {
            bool xOk, yOk;
            next.x = x->text().toDouble(&xOk);
            next.y = y->text().toDouble(&yOk);
            if (!xOk || !std::isfinite(next.x))
                return dialog.invalid(x, QString("节点 %1 的 X 坐标必须是有限数。").arg(next.id));
            if (!yOk || !std::isfinite(next.y))
                return dialog.invalid(y, QString("节点 %1 的 Y 坐标必须是有限数。").arg(next.id));
            const QString error = coordinateError(project, next);
            return error.isEmpty() || dialog.invalid(x, error);
        });
        if (!accepted) return;
        auto& node = m_manager->mutableProject().nodes[row];
        if (node.x == next.x && node.y == next.y) return;
        node = next;
        invalidateResults();
    }

    void MaterialPage::invalidateResults()
    {
        auto& project = m_manager->mutableProject();
        project.nodeResults.clear();
        project.elementResults.clear();
        m_manager->markModified();
    }
}
