#include "MainWindow/NewProjectDialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QVBoxLayout>

namespace TAS
{
    NewProjectDialog::NewProjectDialog(QWidget* parent)
        : QDialog(parent)
    {
        setWindowTitle(QStringLiteral("新建工程"));
        setModal(true);
        resize(520, 340);

        auto* rootLayout = new QVBoxLayout(this);
        auto* formLayout = new QFormLayout();

        m_nameEdit = new QLineEdit(this);
        m_nameEdit->setObjectName(QStringLiteral("newProjectNameEdit"));
        m_nameEdit->setPlaceholderText(QStringLiteral("请输入工程名称"));
        m_nameEdit->setText(QStringLiteral("新建桁架工程"));
        m_nameEdit->selectAll();
        formLayout->addRow(QStringLiteral("工程名称："), m_nameEdit);

        m_descriptionEdit = new QPlainTextEdit(this);
        m_descriptionEdit->setObjectName(QStringLiteral("newProjectDescriptionEdit"));
        m_descriptionEdit->setPlaceholderText(QStringLiteral("可填写工程说明（可选）"));
        m_descriptionEdit->setMaximumHeight(110);
        formLayout->addRow(QStringLiteral("工程描述："), m_descriptionEdit);

        m_unitCombo = new QComboBox(this);
        m_unitCombo->setObjectName(QStringLiteral("newProjectUnitCombo"));
        m_unitCombo->addItem(QStringLiteral("m-N-Pa（国际单位制）"), QStringLiteral("m-N-Pa"));
        m_unitCombo->addItem(QStringLiteral("mm-N-MPa（工程常用）"), QStringLiteral("mm-N-MPa"));
        formLayout->addRow(QStringLiteral("单位体系："), m_unitCombo);

        rootLayout->addLayout(formLayout);
        rootLayout->addStretch(1);

        auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        connect(buttonBox, &QDialogButtonBox::accepted, this, [this]() { accept(); });
        connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
        rootLayout->addWidget(buttonBox);
    }

    QString NewProjectDialog::projectName() const
    {
        return m_nameEdit->text().trimmed();
    }

    QString NewProjectDialog::description() const
    {
        return m_descriptionEdit->toPlainText().trimmed();
    }

    QString NewProjectDialog::unitSystem() const
    {
        return m_unitCombo->currentData().toString();
    }

    void NewProjectDialog::accept()
    {
        if (projectName().isEmpty())
        {
            QMessageBox::warning(this, QStringLiteral("新建工程"),
                                 QStringLiteral("请输入工程名称。"));
            m_nameEdit->setFocus();
            return;
        }
        QDialog::accept();
    }
}
