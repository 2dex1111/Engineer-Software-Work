#include "Parameter/MaterialPage.h"
#include "Common/ProjectManager.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <cmath>

namespace
{
    bool valid(double value)
    {
        return std::isfinite(value) && value > 0;
    }

    QString number(double value)
    {
        return QLocale::c().toString(value, 'g', QLocale::FloatingPointShortest);
    }

    QStringList parameterLabels(const QString& units)
    {
        if (units == "mm-N-MPa")
            return {"弹性模量 E (MPa)", "截面面积 A (mm²)"};
        if (units == "m-N-Pa")
            return {"弹性模量 E (Pa)", "截面面积 A (m²)"};
        return {"弹性模量 E", "截面面积 A"};
    }
}

namespace TAS
{
    MaterialPage::MaterialPage(ProjectManager* manager, QWidget* parent)
        : QWidget(parent), m_manager(manager), m_table(new QTableWidget(this)),
          m_summary(new QLabel(this)), m_edit(new QPushButton("编辑所选杆件", this))
    {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(20, 18, 20, 18);
        layout->setSpacing(12);
        auto* title = new QLabel("材料与截面", this);
        title->setStyleSheet("font-size: 20px; font-weight: bold;");
        layout->addWidget(title);
        m_summary->setTextFormat(Qt::PlainText);
        layout->addWidget(m_summary);

        m_table->setObjectName("materialTable");
        m_table->setColumnCount(5);
        m_table->verticalHeader()->hide();
        m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
        m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_table->setAlternatingRowColors(true);
        layout->addWidget(m_table);

        auto* actions = new QHBoxLayout();
        auto* all = new QPushButton("全选", this);
        m_edit->setObjectName("editMaterial");
        actions->addWidget(new QLabel("双击单行编辑，或用 Ctrl / Shift 多选。", this));
        actions->addStretch();
        actions->addWidget(all);
        actions->addWidget(m_edit);
        layout->addLayout(actions);
        connect(all, &QPushButton::clicked, m_table, &QTableWidget::selectAll);
        connect(m_table, &QTableWidget::itemSelectionChanged, this, [this] {
            m_edit->setEnabled(m_table->selectionModel()->hasSelection());
        });
        connect(m_table, &QTableWidget::cellDoubleClicked, this, &MaterialPage::editSelection);
        connect(m_edit, &QPushButton::clicked, this, &MaterialPage::editSelection);
        connect(manager, &ProjectManager::projectChanged, this, &MaterialPage::refresh);
        refresh();
    }

    void MaterialPage::refresh()
    {
        const auto& project = m_manager->project();
        const auto labels = parameterLabels(project.unitSystem);
        m_table->setHorizontalHeaderLabels({"杆件编号", "起点 → 终点", labels[0], labels[1], "状态"});
        m_table->clearSelection();
        m_edit->setEnabled(false);
        m_table->setRowCount(project.elements.size());
        int invalid = 0;
        for (int row = 0; row < project.elements.size(); ++row)
        {
            const auto& e = project.elements[row];
            QStringList issues;
            if (!valid(e.E)) issues << "E";
            if (!valid(e.A)) issues << "A";
            if (!issues.isEmpty()) ++invalid;
            const QStringList cells = {QString::number(e.id), QString("%1 → %2").arg(e.node1).arg(e.node2),
                                       number(e.E), number(e.A),
                                       issues.isEmpty() ? QString("有效") : issues.join("、") + " 无效"};
            for (int col = 0; col < cells.size(); ++col)
            {
                auto* item = new QTableWidgetItem(cells[col]);
                item->setTextAlignment(Qt::AlignCenter);
                if (col == 4 && !issues.isEmpty()) item->setForeground(QColor("#b93815"));
                m_table->setItem(row, col, item);
            }
        }
        m_summary->setText(project.elements.isEmpty()
            ? QString("暂无杆件。请先建立模型，或打开已有杆件的工程。")
            : QString("单位制 %1    ·    共 %2 根杆件    ·    %3 根需要修正")
                .arg(project.unitSystem).arg(project.elements.size()).arg(invalid));
    }

    void MaterialPage::editSelection()
    {
        const auto rows = m_table->selectionModel()->selectedRows();
        if (rows.isEmpty()) return;

        QDialog dialog(this);
        dialog.setWindowTitle("编辑材料与截面");
        dialog.setMinimumWidth(390);
        // 模型变化时取消编辑，避免把旧行号应用于另一个工程。
        connect(m_manager, &ProjectManager::projectChanged, &dialog, &QDialog::reject);
        auto* form = new QFormLayout(&dialog);
        const auto& project = m_manager->project();
        const auto& elements = project.elements;
        const auto labels = parameterLabels(project.unitSystem);
        const auto& first = elements[rows.first().row()];
        form->addRow(new QLabel(rows.size() == 1 ? QString("杆件 %1").arg(first.id)
                                                 : QString("批量编辑 %1 根杆件").arg(rows.size())));
        struct Field { QLineEdit* input; bool mixed; };
        auto field = [&](double Element::*member, const QString& name, const QString& label) {
            auto* editor = new QLineEdit(&dialog);
            editor->setObjectName(name);
            form->addRow(label, editor);
            editor->setText(number(first.*member));
            for (const auto& index : rows)
            {
                if (elements[index.row()].*member != first.*member)
                {
                    editor->clear();
                    editor->setPlaceholderText("多个值，留空保留各杆件原值");
                    return Field{editor, true};
                }
            }

            return Field{editor, false};
        };
        const auto modulus = field(&Element::E, "modulus", labels[0]);
        const auto area = field(&Element::A, "area", labels[1]);
        form->addRow(new QLabel("请输入正数，支持科学计数法。"));
        if (!project.nodeResults.isEmpty() || !project.elementResults.isEmpty())
            form->addRow(new QLabel("修改参数将清除当前工程中的旧求解结果。"));
        auto* error = new QLabel(&dialog);
        error->setObjectName("parameterError");
        error->setStyleSheet("color: #b93815;");
        form->addRow(error);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        buttons->button(QDialogButtonBox::Ok)->setText("确定");
        buttons->button(QDialogButtonBox::Cancel)->setText("取消");
        form->addRow(buttons);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        QVector<Element> changes;
        connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
            changes.clear();
            for (const auto& index : rows)
            {
                Element e = elements[index.row()];
                auto read = [&](Field field, double& value, const QString& label) {
                    auto* editor = field.input;
                    bool ok = true;
                    if (!editor->text().trimmed().isEmpty() || !field.mixed)
                        value = editor->text().toDouble(&ok);
                    if (ok && valid(value)) return true;
                    error->setText(QString("杆件 %1 的%2必须是大于 0 的有限数。").arg(e.id).arg(label));
                    editor->setFocus();
                    editor->selectAll();
                    return false;
                };
                if (!read(modulus, e.E, labels[0]) || !read(area, e.A, labels[1])) return;
                changes.append(e);
            }
            dialog.accept();
        });
        if (dialog.exec() != QDialog::Accepted) return;

        auto& target = m_manager->mutableProject();
        bool changed = false;
        for (int i = 0; i < rows.size(); ++i)
        {
            auto& e = target.elements[rows[i].row()];
            if (e.E == changes[i].E && e.A == changes[i].A) continue;
            e.E = changes[i].E;
            e.A = changes[i].A;
            changed = true;
        }
        if (changed)
        {
            target.nodeResults.clear();
            target.elementResults.clear();
            m_manager->markModified();
        }
    }
}
