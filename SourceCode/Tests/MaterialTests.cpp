#include <QtTest>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include "Common/ProjectManager.h"
#include "Common/TASModuleKeys.h"
#include "MainWindow/TASMainWindow.h"

class MaterialTests : public QObject
{
    Q_OBJECT
    TAS::MainWindow window;
    TAS::ProjectManager* manager = window.projectManager();
    QWidget* page = window.modulePage(TAS::ModuleKeys::Material);
    QTableWidget* table = page->findChild<QTableWidget*>("materialTable");
    QPushButton* edit = page->findChild<QPushButton*>("editMaterial");

    void submit(QString modulus, QString area, bool expectError = false)
    {
        QVERIFY(edit->isEnabled());
        QTimer::singleShot(0, page, [=] {
            auto* dialog = page->findChild<QDialog*>();
            if (!dialog) return;
            auto* e = dialog->findChild<QLineEdit*>("modulus");
            auto* a = dialog->findChild<QLineEdit*>("area");
            if (!modulus.isNull()) e->setText(modulus);
            if (!area.isNull()) a->setText(area);
            dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
            const bool blocked = dialog->isVisible();
            if (blocked) dialog->reject();
            QCOMPARE(blocked, expectError);
            if (blocked) QVERIFY(!dialog->findChild<QLabel*>("parameterError")->text().isEmpty());
        });
        edit->click();
    }

private slots:
    void init()
    {
        QVERIFY(table && edit);
        manager->newProject("M3", {}, "mm-N-MPa", false);
        QCOMPARE(table->rowCount(), 0);
        QVERIFY(!edit->isEnabled());
        auto& p = manager->mutableProject();
        p.nodes = {{1,0,0}, {2,1,0}, {3,1,1}};
        p.elements = {{42,1,2,210000,70}, {7,2,3,190000,80}};
        p.nodeResults = {{2,1,1}};
        p.elementResults = {{7,20}};
        manager->markModified(false);
        QCOMPARE(table->rowCount(), 2);
        QVERIFY(table->horizontalHeaderItem(2)->text().contains("MPa"));
        table->selectRow(1);
    }

    void sampleRoundTrip()
    {
        QVERIFY(window.openProjectFile(QStringLiteral(TAS_SAMPLE_DIR "/sample_three_bar_truss.tasproj")));
        window.showModulePage(TAS::ModuleKeys::Material);
        QCOMPARE(table->rowCount(), 3);
        table->selectAll();
        submit("2.1e11", "1.2e-3");
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("copy.tasproj");
        QVERIFY(window.saveProjectAsFile(path));
        QVERIFY(window.openProjectFile(path));
        QCOMPARE(manager->project().elements.size(), 3);
        for (const auto& e : manager->project().elements)
        {
            QCOMPARE(e.E, 2.1e11);
            QCOMPARE(e.A, 0.0012);
        }
    }

    void singleAndReopen()
    {
        submit("2.05e5", "12.5");
        QVERIFY(manager->isModified());
        const auto& p = manager->project();
        QVERIFY(p.nodeResults.isEmpty() && p.elementResults.isEmpty());
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("material.tasproj");
        QVERIFY(window.saveProjectAsFile(path));
        manager->newProject();
        QVERIFY(table->horizontalHeaderItem(3)->text().contains("(m²)"));
        QVERIFY(window.openProjectFile(path));
        QCOMPARE(p.elements.size(), 2);
        QCOMPARE(p.elements[0].E, 210000.);
        QCOMPARE(p.elements[0].A, 70.);
        QCOMPARE(p.elements[1].id, 7);
        QCOMPARE(p.elements[1].E, 205000.);
        QCOMPARE(p.elements[1].A, 12.5);
        QCOMPARE(table->item(1,3)->text(), QString("12.5"));
    }

    void mixedBatch()
    {
        table->selectAll();
        submit({}, "2e2");
        const auto& elements = manager->project().elements;
        QCOMPARE(elements[0].E, 210000.);
        QCOMPARE(elements[1].E, 190000.);
        QCOMPARE(elements[0].A, 200.);
        QCOMPARE(elements[1].A, 200.);
    }

    void unchanged()
    {
        submit({}, {});
        QVERIFY(!manager->isModified());
        QCOMPARE(manager->project().elementResults.size(), 1);
    }

    void invalid()
    {
        for (const QString& bad : QStringList{"", "0", "-1", "NaN", "inf", "1e999", "x"})
        {
            submit(bad, "30", true);
            submit("1e5", bad, true);
        }
        QVERIFY(!manager->isModified());
        QCOMPARE(manager->project().elements[1].E, 190000.);
        QCOMPARE(manager->project().elements[1].A, 80.);
        QCOMPARE(manager->project().nodeResults.size(), 1);
    }

    void invalidMixedBatch()
    {
        manager->mutableProject().elements[1].E = 0;
        manager->markModified(false);
        QVERIFY(table->item(1,4)->text().contains("E"));
        table->selectAll();
        submit({}, "55", true);
        QCOMPARE(manager->project().elements[0].A, 70.);
        QVERIFY(!manager->isModified());
        submit("200000", "55");
        QCOMPARE(manager->project().elements[1].E, 200000.);
        QCOMPARE(manager->project().elements[0].A, 55.);
    }
};

QTEST_MAIN(MaterialTests)
#include "MaterialTests.moc"
