#include "Common/ProjectManager.h"
#include "Parameter/MaterialModule.h"
#ifdef TAS_PARAMETER_TEST_SOLVER
#include "Solver/OpenRadiossDeck.h"
#endif

#include <QtTest>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTabWidget>
#include <QTimer>
#include <functional>
#include <memory>

class MaterialIntegrationTests : public QObject
{
    Q_OBJECT
    std::unique_ptr<TAS::MainWindow> window;
    TAS::ProjectManager* manager;
    QWidget* page;
    QTableWidget* elements;
    QTableWidget* nodes;
    const QString sample = QStringLiteral(TAS_SAMPLE_DIR "/sample_three_bar_truss.tasproj");

    void edit(const char* buttonName, const std::function<void(QDialog*)>& action)
    {
        auto* button = page->findChild<QPushButton*>(buttonName);
        QVERIFY(button && button->isEnabled());
        bool opened = false;
        QTimer timer;
        timer.setSingleShot(true);
        connect(&timer, &QTimer::timeout, this, [&] {
            auto* dialog = page->findChild<QDialog*>();
            if (!dialog) return;
            opened = true;
            action(dialog);
            if (dialog->isVisible()) dialog->reject();
        });
        timer.start(0);
        button->click();
        QVERIFY(opened);
    }

    static void confirm(QDialog* dialog)
    {
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    }

private slots:
    void init()
    {
        window = std::make_unique<TAS::MainWindow>();
        manager = window->projectManager();
        auto* placeholder = window->modulePage(TAS::ModuleKeys::Material);
        QVERIFY(TAS::installMaterialPage(*window));
        page = window->modulePage(TAS::ModuleKeys::Material);
        QVERIFY(page && page != placeholder);
        elements = page->findChild<QTableWidget*>("materialTable");
        nodes = page->findChild<QTableWidget*>("nodeParameterTable");
        QVERIFY(elements && nodes);
        QCOMPARE(elements->rowCount(), 0);
        QVERIFY(window->openProjectFile(sample));
        window->showModulePage(TAS::ModuleKeys::Material);
        auto* stack = window->findChild<QStackedWidget*>("pageStack");
        QVERIFY(stack && stack->currentWidget() == page);
        QCOMPARE(elements->rowCount(), 3);
        QCOMPARE(nodes->rowCount(), 3);
    }

    void cleanup() { window.reset(); }

    void sharedEditAndReopen()
    {
        auto& project = manager->mutableProject();
        project.nodeResults = {{3, 0, -0.1}};
        project.elementResults = {{1, 100}};
        project.inactiveLoadCases = {{"wind", {{3, -8, 0}}}};
        manager->markModified(false);
        QSignalSpy changes(manager, &TAS::ProjectManager::projectChanged);
        elements->selectAll();
        edit("editMaterial", [](QDialog* dialog) {
            dialog->findChild<QLineEdit*>("modulus")->setText("2.1e11");
            dialog->findChild<QLineEdit*>("area")->setText("0.0012");
            dialog->findChild<QLineEdit*>("poisson")->setText("0.29");
            confirm(dialog);
        });
        QCOMPARE(changes.count(), 1);
        QVERIFY(manager->isModified());
        QVERIFY(project.nodeResults.isEmpty() && project.elementResults.isEmpty());
        for (const auto& e : project.elements)
        {
            QCOMPARE(e.E, 2.1e11);
            QCOMPARE(e.A, 0.0012);
            QVERIFY(e.nu.has_value());
            QCOMPARE(*e.nu, 0.29);
        }
        page->findChild<QTabWidget*>("parameterTabs")->setCurrentIndex(1);
        nodes->selectRow(2);
        edit("editNodeCoordinates", [](QDialog* dialog) {
            dialog->findChild<QLineEdit*>("nodeY")->setText("3.2");
            confirm(dialog);
        });
        QCOMPARE(changes.count(), 2);
        QCOMPARE(project.nodes.at(2).y, 3.2);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto file = dir.filePath("shared.tasproj");
        QVERIFY(window->saveProjectAsFile(file));
        QVERIFY(!manager->isModified());
        QVERIFY(window->openProjectFile(sample));
        QCOMPARE(project.nodes.at(2).y, 3.);
        QVERIFY(!project.elements.at(0).nu.has_value());
        QVERIFY(window->openProjectFile(file));
        QCOMPARE(elements->item(1, 3)->text(), QString("0.0012"));
        QCOMPARE(nodes->item(2, 2)->text(), QString("3.2"));
        QCOMPARE(project.elements.at(2).E, 2.1e11);
        QVERIFY(project.elements.at(0).nu.has_value());
        QCOMPARE(*project.elements.at(0).nu, 0.29);
        QCOMPARE(elements->item(0, 4)->text(), QString("0.29"));
        QCOMPARE(project.loads.at(0).fy, -10000.);
        QCOMPARE(project.boundaryConditions.size(), 2);
        QCOMPARE(project.inactiveLoadCases.size(), 1);
        QCOMPARE(project.inactiveLoadCases.first().loads.first().fx, -8.);
    }

#ifdef TAS_PARAMETER_TEST_SOLVER
    void solverInputUsesEditedParameters()
    {
        elements->selectAll();
        edit("editMaterial", [](QDialog* dialog) {
            dialog->findChild<QLineEdit*>("modulus")->setText("1.95e11");
            dialog->findChild<QLineEdit*>("area")->setText("0.0025");
            dialog->findChild<QLineEdit*>("poisson")->setText("0.28");
            confirm(dialog);
        });
        QString deck, error;
        QVERIFY2(TAS::OpenRadiossDeck::generateStarter(manager->project(), &deck, &error), qPrintable(error));
        const auto lines = deck.split('\n');
        const int material = lines.indexOf("/MAT/LAW1/1");
        const int section = lines.indexOf("/PROP/TYPE2/1");
        QVERIFY(material >= 0 && section >= 0);
        QCOMPARE(lines.value(material + 3).left(20).toDouble(), 1.95e11);
        QVERIFY(qAbs(lines.value(material + 3).mid(20, 20).toDouble() - 0.28) < 1e-12);
        QCOMPARE(lines.value(section + 2).left(20).toDouble(), 0.0025);
    }
#endif

    void externalChangesRefreshPage()
    {
        auto& project = manager->mutableProject();
        project.unitSystem = "mm-N-MPa";
        project.elements = {{7, 2, 1, 205000, 72}};
        project.elements[0].nu = 0.27;
        project.nodes = {{1, 0, 0}, {2, 120, 0}};
        manager->markModified();
        QCOMPARE(elements->rowCount(), 1);
        QCOMPARE(nodes->rowCount(), 2);
        QCOMPARE(elements->item(0, 0)->text(), QString("7"));
        QCOMPARE(elements->item(0, 3)->text(), QString("72"));
        QCOMPARE(elements->item(0, 4)->text(), QString("0.27"));
        QVERIFY(elements->horizontalHeaderItem(2)->text().contains("MPa"));
        QCOMPARE(nodes->horizontalHeaderItem(1)->text(), QString("X (mm)"));
        QCOMPARE(nodes->item(1, 1)->text(), QString("120"));
    }

    void poissonEditsSharedProject()
    {
        QSignalSpy changes(manager, &TAS::ProjectManager::projectChanged);
        elements->selectRow(0);
        edit("editMaterial", [](QDialog* dialog) {
            auto* ratio = dialog->findChild<QLineEdit*>("poisson");
            QVERIFY(ratio && ratio->isEnabled());
            QVERIFY(ratio->placeholderText().contains("未设置"));
            ratio->setText("0.5");
            confirm(dialog);
            QVERIFY(dialog->isVisible());
            QVERIFY(dialog->findChild<QLabel*>("parameterError")->text().contains("泊松比"));
            ratio->setText("0.3");
            confirm(dialog);
            QVERIFY(!dialog->isVisible());
        });
        QCOMPARE(changes.count(), 1);
        QVERIFY(manager->isModified());
        QVERIFY(manager->project().elements.at(0).nu.has_value());
        QCOMPARE(*manager->project().elements.at(0).nu, 0.3);
        QCOMPARE(elements->item(0, 4)->text(), QString("0.3"));

        elements->selectRow(0);
        edit("editMaterial", [](QDialog* dialog) {
            auto* ratio = dialog->findChild<QLineEdit*>("poisson");
            QVERIFY(ratio && ratio->isEnabled());
            QCOMPARE(ratio->text(), QString("0.3"));
            ratio->clear();
            confirm(dialog);
        });
        QVERIFY(!manager->project().elements.at(0).nu.has_value());
        QCOMPARE(elements->item(0, 4)->text(), QString("未设置"));
        QVERIFY(!manager->project().toJson()["elements"].toArray()[0].toObject().contains("nu"));
    }

    void invalidBatchPreservesResults()
    {
        manager->mutableProject().elementResults = {{1, 100}};
        manager->markModified(false);
        const auto before = manager->project().toJson();
        elements->selectAll();
        edit("editMaterial", [](QDialog* dialog) {
            dialog->findChild<QLineEdit*>("modulus")->setText("1e11");
            dialog->findChild<QLineEdit*>("area")->setText("0");
            confirm(dialog);
            QVERIFY(dialog->isVisible());
            QVERIFY(dialog->findChild<QLabel*>("parameterError")->text().contains("截面面积"));
        });
        QCOMPARE(manager->project().toJson(), before);
        QVERIFY(!manager->isModified());
    }

    void switchDuringEdit()
    {
        elements->selectRow(2);
        edit("editMaterial", [&](QDialog* dialog) {
            dialog->findChild<QLineEdit*>("area")->setText("5");
            QVERIFY(manager->newProject("empty", {}, "m-N-Pa", false));
            QVERIFY(!dialog->isVisible());
        });
        QCOMPARE(elements->rowCount(), 0);
        QCOMPARE(nodes->rowCount(), 0);
        QVERIFY(!manager->isModified());
        QVERIFY(window->openProjectFile(sample));
        QCOMPARE(manager->project().elements.at(2).A, 0.001);
    }
};

QTEST_MAIN(MaterialIntegrationTests)
#include "MaterialIntegrationTests.moc"
