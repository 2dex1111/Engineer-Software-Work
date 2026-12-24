#include "Parameter/MaterialPage.h"
#include "Parameter/ParameterDocument.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QMainWindow>
#include <QMessageBox>
#include <QToolBar>

class ParameterWindow final : public QMainWindow
{
public:
    ParameterWindow()
    {
        resize(1040, 620);
        setCentralWidget(new TAS::MaterialPage(&document, this));
        auto* toolbar = addToolBar("工程");
        toolbar->setMovable(false);
        auto* open = toolbar->addAction("打开工程");
        open->setShortcut(QKeySequence::Open);
        save = toolbar->addAction("另存为");
        save->setShortcuts({QKeySequence::Save, QKeySequence::SaveAs});
        save->setEnabled(false);
        connect(open, &QAction::triggered, this, [this] {
            const auto file = QFileDialog::getOpenFileName(this, "打开桁架工程", path, "TAS 工程 (*.tasproj)");
            if (!file.isEmpty() && mayClose()) load(file);
        });
        connect(save, &QAction::triggered, this, [this] { saveAs(); });
        connect(document.manager(), &TAS::ProjectManager::projectChanged, this, [this] {
            setWindowModified(document.manager()->isModified());
        });
        updateTitle();
    }

    void load(const QString& file)
    {
        QString error;
        if (!document.openProjectFile(file, &error))
        {
            QMessageBox::warning(this, "打开失败", error);
            return;
        }
        path = QFileInfo(file).absoluteFilePath();
        updateTitle();
    }

protected:
    void closeEvent(QCloseEvent* event) override
    {
        if (mayClose()) event->accept();
        else event->ignore();
    }

private:
    void updateTitle()
    {
        setWindowTitle(QString("TAS 成员 3 | 材料与截面 | %1[*]").arg(
            path.isEmpty() ? QString("请打开工程") : QFileInfo(path).fileName()));
        save->setEnabled(!path.isEmpty());
    }

    bool saveAs()
    {
        const QFileInfo input(path);
        const QString proposal = input.absolutePath() + "/" + input.completeBaseName() + "_M3.tasproj";
        QFileDialog dialog(this, "另存为新工程", proposal, "TAS 工程 (*.tasproj)");
        dialog.setAcceptMode(QFileDialog::AcceptSave);
        dialog.setDefaultSuffix("tasproj");
        if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty()) return false;
        const auto file = dialog.selectedFiles().first();
        if (!file.endsWith(".tasproj", Qt::CaseInsensitive))
        {
            QMessageBox::information(this, "文件类型", "请选择 .tasproj 格式的工程文件。");
            return false;
        }
        if (QFileInfo(file) == input)
        {
            QMessageBox::information(this, "保留原工程", "请选择新的文件名。");
            return false;
        }
        QString error;
        if (!document.saveProjectAsFile(file, &error))
        {
            QMessageBox::warning(this, "保存失败", error);
            return false;
        }
        path = file;
        updateTitle();
        return true;
    }

    bool mayClose()
    {
        if (!document.manager()->isModified()) return true;
        auto choice = QMessageBox::question(this, "尚未保存", "是否另存参数修改？",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
        return choice == QMessageBox::Discard || (choice == QMessageBox::Save && saveAs());
    }

    QAction* save;
    TAS::ParameterDocument document;
    QString path;
};

int main(int argc, char** argv)
{
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    ParameterWindow window;
    if (app.arguments().size() > 1) window.load(app.arguments().at(1));
    window.show();
    return app.exec();
}
