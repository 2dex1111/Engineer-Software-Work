#include <QtTest>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>

#include "MainWindow/TASMainWindow.h"
#include "Common/TASModuleKeys.h"
#include "Common/ProjectManager.h"
#include "Load/BoundaryPage.h"
#include "Load/LoadConditionService.h"
#include "Load/LoadPage.h"

using namespace TAS;

class TASLoadGuiTests : public QObject
{
    Q_OBJECT
private slots:
    void pagesAndOperations();
};

void TASLoadGuiTests::pagesAndOperations()
{
    MainWindow w;
    auto* manager = w.projectManager();

    // 应用实际通过 TASModuleInstaller::installModulePages() 注册；单元测试只链接 TASGui/TASLoad，
    // 使用与安装器相同的公开注册接口完成页面注册。
    QVERIFY(w.registerModulePage(QString::fromLatin1(ModuleKeys::Load), new LoadPage(*manager)));
    QVERIFY(w.registerModulePage(QString::fromLatin1(ModuleKeys::Constraint), new BoundaryPage(*manager)));

    auto& project = manager->mutableProject();
    project.nodes = {{1,0,0},{2,4,0},{3,2,3}};
    project.elements = {{1,1,2,1,1},{2,2,3,1,1},{3,3,1,1}};
    manager->markModified();

    auto* load = w.modulePage(ModuleKeys::Load);
    auto* bc = w.modulePage(ModuleKeys::Constraint);
    QCOMPARE(load->objectName(), QStringLiteral("loadPage"));
    QCOMPARE(bc->objectName(), QStringLiteral("boundaryPage"));
    auto* nodes = load->findChild<QComboBox*>("loadNodeCombo");
    auto* mode = load->findChild<QComboBox*>("loadInputMode");
    auto* first = load->findChild<QLineEdit*>("loadFirstValue");
    auto* second = load->findChild<QLineEdit*>("loadSecondValue");
    auto* table = load->findChild<QTableWidget*>("loadTable");
    QVERIFY(nodes && mode && first && second && table);
    QCOMPARE(nodes->count(), 3);
    nodes->setCurrentIndex(nodes->findData(3));
    mode->setCurrentIndex(1);
    first->setText("10000"); second->setText("-90");
    load->findChild<QPushButton*>("addLoad")->click();
    QCOMPARE(table->rowCount(), 1);
    QCOMPARE(project.loads.at(0).fx, 0.0);
    QCOMPARE(project.loads.at(0).fy, -10000.0);

    table->setCurrentCell(0, 0); table->selectRow(0);
    mode->setCurrentIndex(0);
    first->setText("2000"); second->setText("3000");
    load->findChild<QPushButton*>("editLoad")->click();
    QCOMPARE(project.loads.at(0).fx, 2000.0);
    QCOMPARE(project.loads.at(0).fy, 3000.0);
    LoadConditionService service(*manager);
    QVERIFY(service.createCase(QStringLiteral("工况2")));
    QCOMPARE(table->rowCount(), 0);
    auto* combo = load->findChild<QComboBox*>("loadCaseCombo");
    combo->setCurrentIndex(combo->findText(QStringLiteral("默认工况")));
    QCOMPARE(table->rowCount(), 1);
    QCOMPARE(project.loads.at(0).fx, 2000.0);
    table->setCurrentCell(0, 0); table->selectRow(0);
    load->findChild<QPushButton*>("deleteLoad")->click();
    QVERIFY(project.loads.isEmpty());

    auto* bNodes = bc->findChild<QComboBox*>("boundaryNodeCombo");
    auto* preset = bc->findChild<QComboBox*>("boundaryPreset");
    auto* bTable = bc->findChild<QTableWidget*>("boundaryTable");
    auto* status = bc->findChild<QLabel*>("boundaryStatus");
    QVERIFY(bNodes && preset && bTable && status);
    QVERIFY(status->text().contains(QStringLiteral("不足")));
    bNodes->setCurrentIndex(bNodes->findData(1));
    preset->setCurrentIndex(preset->findData(3));
    bc->findChild<QPushButton*>("addBoundary")->click();
    bNodes->setCurrentIndex(bNodes->findData(2));
    preset->setCurrentIndex(preset->findData(2));
    bc->findChild<QPushButton*>("addBoundary")->click();
    QCOMPARE(bTable->rowCount(), 2);
    QVERIFY(status->text().contains(QStringLiteral("通过")));
    bTable->setCurrentCell(1, 0); bTable->selectRow(1);
    preset->setCurrentIndex(preset->findData(1));
    bc->findChild<QPushButton*>("editBoundary")->click();
    QVERIFY(project.boundaryConditions.at(1).fixX);
    QVERIFY(status->text().contains(QStringLiteral("不足")));
    bTable->setCurrentCell(1, 0); bTable->selectRow(1);
    bc->findChild<QPushButton*>("deleteBoundary")->click();
    QCOMPARE(bTable->rowCount(), 1);
}

QTEST_MAIN(TASLoadGuiTests)
#include "TASLoadGuiTests.moc"
