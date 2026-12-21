#pragma once

#include <QDialog>
#include <QString>

class QComboBox;
class QLineEdit;
class QPlainTextEdit;

namespace TAS
{
    /**
     * @brief “新建工程”对话框：输入工程名称、描述和单位体系。
     */
    class NewProjectDialog : public QDialog
    {
    public:
        explicit NewProjectDialog(QWidget* parent = nullptr);

        QString projectName() const;
        QString description() const;
        QString unitSystem() const;

    public:
        void accept() override;

    private:
        QLineEdit* m_nameEdit = nullptr;
        QPlainTextEdit* m_descriptionEdit = nullptr;
        QComboBox* m_unitCombo = nullptr;
    };
}
