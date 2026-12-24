#include <QtTest>
#include <QCoreApplication>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QWidget>

#include "Common/ProjectManager.h"
#include "Common/TASProject.h"
#include "Common/TASModuleKeys.h"
#include "MainWindow/TASMainWindow.h"

class TASGuiTests : public QObject
{
    Q_OBJECT
private slots:
    void initialWindowState();
    void openProjectUpdatesUi();
    void saveProjectUpdatesState();
    void replaceModulePage();
};

void TASGuiTests::initialWindowState()
{
    TAS::MainWindow window;

    QVERIFY(window.windowTitle().contains(QStringLiteral("TAS")));
    QVERIFY(window.windowTitle().contains(QStringLiteral("未命名工程")));
    QVERIFY(!window.windowTitle().endsWith(QStringLiteral("*")));

    auto* nameLabel = window.findChild<QLabel*>(QStringLiteral("overviewProjectName"));
    QVERIFY(nameLabel != nullptr);
    QCOMPARE(nameLabel->text(), QStringLiteral("未命名工程"));

    auto* nodeCountLabel = window.findChild<QLabel*>(QStringLiteral("overviewNodeCount"));
    QVERIFY(nodeCountLabel != nullptr);
    QCOMPARE(nodeCountLabel->text(), QStringLiteral("0"));

    auto* moduleTree = window.findChild<QTreeWidget*>(QStringLiteral("moduleTree"));
    QVERIFY(moduleTree != nullptr);
    QCOMPARE(moduleTree->topLevelItemCount(), 1);
    QCOMPARE(moduleTree->topLevelItem(0)->childCount(), 7);

    auto* pageStack = window.findChild<QStackedWidget*>(QStringLiteral("pageStack"));
    QVERIFY(pageStack != nullptr);

    QVERIFY(window.modulePage(TAS::ModuleKeys::Overview) != nullptr);
    QVERIFY(window.modulePage(TAS::ModuleKeys::Model) != nullptr);
    QVERIFY(window.modulePage(TAS::ModuleKeys::Material) != nullptr);
    QVERIFY(window.modulePage(TAS::ModuleKeys::Load) != nullptr);
    QVERIFY(window.modulePage(TAS::ModuleKeys::Constraint) != nullptr);
    QVERIFY(window.modulePage(TAS::ModuleKeys::Solver) != nullptr);
    QVERIFY(window.modulePage(TAS::ModuleKeys::Result) != nullptr);
}

void TASGuiTests::openProjectUpdatesUi()
{
    TAS::TASProject project;
    project.name = QStringLiteral("GUI 测试桁架");
    project.unitSystem = QStringLiteral("mm-N-MPa");
    project.solver.solverName = QStringLiteral("OpenRadioss");
    project.nodes = {{1, 0.0, 0.0}, {2, 4.0, 0.0}};
    project.elements = {{1, 1, 2, 2.1e11, 0.01}};
    project.loads = {{2, 1000.0, -2000.0}};
    project.boundaryConditions = {{1, true, true}};

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("gui-open.tasproj"));
    QString error;
    QVERIFY2(project.save(path, &error), qPrintable(error));

    TAS::MainWindow window;
    QVERIFY(window.openProjectFile(path));
    QVERIFY(window.windowTitle().contains(QStringLiteral("GUI 测试桁架")));
    QVERIFY(!window.windowTitle().endsWith(QStringLiteral("*")));

    auto* nameLabel = window.findChild<QLabel*>(QStringLiteral("overviewProjectName"));
    QVERIFY(nameLabel != nullptr);
    QCOMPARE(nameLabel->text(), QStringLiteral("GUI 测试桁架"));

    auto* nodeCountLabel = window.findChild<QLabel*>(QStringLiteral("overviewNodeCount"));
    QVERIFY(nodeCountLabel != nullptr);
    QCOMPARE(nodeCountLabel->text(), QStringLiteral("2"));

    auto* elementCountLabel = window.findChild<QLabel*>(QStringLiteral("overviewElementCount"));
    QVERIFY(elementCountLabel != nullptr);
    QCOMPARE(elementCountLabel->text(), QStringLiteral("1"));

    auto* unitLabel = window.findChild<QLabel*>(QStringLiteral("overviewUnitSystem"));
    QVERIFY(unitLabel != nullptr);
    QCOMPARE(unitLabel->text(), QStringLiteral("mm-N-MPa"));

    QVERIFY(window.projectManager()->filePath().endsWith(QStringLiteral("gui-open.tasproj")));
}

void TASGuiTests::saveProjectUpdatesState()
{
    TAS::MainWindow window;
    window.projectManager()->mutableProject().name = QStringLiteral("保存测试");
    window.projectManager()->mutableProject().nodes = {{1, 0.0, 0.0}};
    window.projectManager()->markModified();

    QVERIFY(window.windowTitle().contains(QStringLiteral("保存测试")));
    QVERIFY(window.windowTitle().endsWith(QStringLiteral("*")));

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("gui-save.tasproj"));
    QVERIFY(window.saveProjectAsFile(path));
    QVERIFY(!window.projectManager()->isModified());
    QVERIFY(!window.windowTitle().endsWith(QStringLiteral("*")));
    QVERIFY(QFile::exists(path));

    TAS::TASProject loaded;
    QString error;
    QVERIFY2(TAS::TASProject::load(path, loaded, &error), qPrintable(error));
    QCOMPARE(loaded.name, QStringLiteral("保存测试"));
    QCOMPARE(loaded.nodes.size(), 1);
}

void TASGuiTests::replaceModulePage()
{
    TAS::MainWindow window;
    window.show();
    QCoreApplication::processEvents();

    auto* overview = window.modulePage(TAS::ModuleKeys::Overview);
    QVERIFY(overview != nullptr);
    QVERIFY(overview->isVisible());

    auto* replacement = new QWidget();
    QVERIFY(window.registerModulePage(TAS::ModuleKeys::Model, replacement));
    QCOMPARE(window.modulePage(TAS::ModuleKeys::Model), replacement);
    QVERIFY(overview->isVisible());
    QVERIFY(!replacement->isVisible());

    window.showModulePage(TAS::ModuleKeys::Model);
    QCoreApplication::processEvents();
    QVERIFY(replacement->isVisible());

    auto* activeReplacement = new QWidget();
    QVERIFY(window.registerModulePage(TAS::ModuleKeys::Model, activeReplacement));
    QCOMPARE(window.modulePage(TAS::ModuleKeys::Model), activeReplacement);
    QVERIFY(activeReplacement->isVisible());

    QWidget unusedPage;
    QVERIFY(!window.registerModulePage(QStringLiteral("unknown-key"), &unusedPage));
    QVERIFY(!window.registerModulePage(TAS::ModuleKeys::Overview, &unusedPage));
}

QTEST_MAIN(TASGuiTests)

#include "TASGuiTests.moc"
