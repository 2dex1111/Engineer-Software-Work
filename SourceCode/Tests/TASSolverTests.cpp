#include <QtTest>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QSignalSpy>
#include <QTemporaryDir>

#include <cmath>

#include "Common/ProjectManager.h"
#include "Common/TASModuleKeys.h"
#include "Common/TASProject.h"
#include "MainWindow/TASMainWindow.h"
#include "Solver/OpenRadiossDeck.h"
#include "Solver/OpenRadiossResult.h"
#include "Solver/SolverInputValidator.h"
#include "Solver/SolverPage.h"
#include "Solver/SolverService.h"

namespace
{
    QString fakeSolverPath()
    {
        return QDir(QCoreApplication::applicationDirPath())
            .filePath(QStringLiteral("TASFakeRadioss.exe"));
    }

    TAS::TASProject makeSampleProject()
    {
        TAS::TASProject project;
        project.name = QStringLiteral("三杆平面桁架");
        project.unitSystem = QStringLiteral("m-N-Pa");
        project.solver.solverName = QStringLiteral("OpenRadioss");
        project.solver.executablePath = fakeSolverPath();
        project.solver.enginePath = fakeSolverPath();
        project.solver.inputFileName = QStringLiteral("tas_model_0000.rad");
        project.solver.outputFileName = QStringLiteral("tas_results.tasres");
        project.solver.analysisMethod = QStringLiteral("dynamic-relaxation");
        project.solver.threads = 1;
        project.solver.timeoutSeconds = 30;
        project.nodes = {{1, 0.0, 0.0}, {2, 4.0, 0.0}, {3, 2.0, 3.0}};
        project.elements = {
            {1, 1, 2, 2.0e11, 0.001},
            {2, 1, 3, 2.0e11, 0.001},
            {3, 2, 3, 2.0e11, 0.001},
        };
        project.loads = {{3, 0.0, -10000.0}};
        project.boundaryConditions = {{1, true, true}, {2, false, true}};
        return project;
    }

    TAS::TASProject makeMillimetreProject()
    {
        TAS::TASProject project = makeSampleProject();
        project.unitSystem = QStringLiteral("mm-N-MPa");
        project.nodes = {{1, 0.0, 0.0}, {2, 4000.0, 0.0}, {3, 2000.0, 3000.0}};
        for (TAS::Element& element : project.elements)
        {
            element.E = 2.0e5;
            element.A = 1000.0;
        }
        project.solver.density = 0.0;
        return project;
    }

}

class TASSolverTests : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void validatesSampleModel();
    void rejectsInvalidModels();
    void resolvesRunFiles();
    void generatesStarterDeck();
    void generatesMillimetreDeck();
    void generatesMultipleMaterialGroups();
    void generatesEngineDecks();
    void parsesDisplacementOutput();
    void computesAxialForces();
    void serviceRunsFakeSolver();
    void unifiedQualityValidatorBlocksMechanism();
    void serviceReportsFailures();
    void serviceCancels();
    void serviceTimesOut();
    void pageCanBeRegistered();
    void captureSolverScreenshot();
    void realSolverIfAvailable();
};

void TASSolverTests::initTestCase()
{
    QVERIFY2(QFile::exists(fakeSolverPath()),
             qPrintable(QStringLiteral("缺少假求解器：%1").arg(fakeSolverPath())));
    qputenv("TAS_FAKE_MODE", "ok");
}

void TASSolverTests::validatesSampleModel()
{
    const TAS::TASProject project = makeSampleProject();
    const TAS::SolverValidationResult model = TAS::SolverInputValidator::validateModel(project);
    QVERIFY2(model.ok(), qPrintable(model.errors.join(QLatin1Char('\n'))));
    const TAS::SolverValidationResult all = TAS::SolverInputValidator::validateAll(project);
    QVERIFY2(all.ok(), qPrintable(all.errors.join(QLatin1Char('\n'))));
}

void TASSolverTests::rejectsInvalidModels()
{
    TAS::TASProject project = makeSampleProject();
    project.nodes.clear();
    QVERIFY(!TAS::SolverInputValidator::validateModel(project).ok());

    project = makeSampleProject();
    project.nodes.append(project.nodes.first());
    QVERIFY(!TAS::SolverInputValidator::validateModel(project).ok());

    project = makeSampleProject();
    project.elements[0].E = 0.0;
    QVERIFY(!TAS::SolverInputValidator::validateModel(project).ok());

    project = makeSampleProject();
    project.boundaryConditions.clear();
    QVERIFY(!TAS::SolverInputValidator::validateModel(project).ok());

    project = makeSampleProject();
    project.unitSystem = QStringLiteral("cm-kg");
    QVERIFY(!TAS::SolverInputValidator::validateModel(project).ok());
}

void TASSolverTests::resolvesRunFiles()
{
    QString root;
    QString error;
    QVERIFY2(TAS::OpenRadiossDeck::resolveRunRoot(QStringLiteral("tas_model_0000.rad"), &root, &error),
             qPrintable(error));
    QCOMPARE(root, QStringLiteral("tas_model"));
    QCOMPARE(TAS::OpenRadiossDeck::starterFileName(root), QStringLiteral("tas_model_0000.rad"));
    QCOMPARE(TAS::OpenRadiossDeck::engineFileName(root), QStringLiteral("tas_model_0001.rad"));

    QVERIFY(TAS::OpenRadiossDeck::resolveRunRoot(QStringLiteral("tas_model_0001.rad"), &root, &error));
    QCOMPARE(root, QStringLiteral("tas_model"));
    QVERIFY(TAS::OpenRadiossDeck::resolveRunRoot(QStringLiteral("tas_model.rad"), &root, &error));
    QCOMPARE(root, QStringLiteral("tas_model"));
    QVERIFY(!TAS::OpenRadiossDeck::resolveRunRoot(QStringLiteral("../bad_0000.rad"), &root, &error));
    QVERIFY(!error.isEmpty());
}

void TASSolverTests::generatesStarterDeck()
{
    const TAS::TASProject project = makeSampleProject();
    QString deck;
    QString error;
    QVERIFY2(TAS::OpenRadiossDeck::generateStarter(project, &deck, &error), qPrintable(error));

    QVERIFY(deck.startsWith(QStringLiteral("#RADIOSS STARTER")));
    QVERIFY(deck.contains(QStringLiteral("/BEGIN")));
    QVERIFY(deck.contains(QStringLiteral("TAS_TRUSS")));
    QVERIFY(deck.contains(QStringLiteral("                  kg                   m                   s")));
    QVERIFY(deck.contains(QStringLiteral("         1 0.0000000000000E+00 0.0000000000000E+00")));
    QVERIFY(deck.contains(QStringLiteral("/MAT/LAW1/1")));
    QVERIFY(deck.contains(QStringLiteral(" 7.8500000000000E+03")));
    QVERIFY(deck.contains(QStringLiteral(" 2.0000000000000E+11 3.0000000000000E-01")));
    QVERIFY(deck.contains(QStringLiteral("/PROP/TYPE2/1")));
    QVERIFY(deck.contains(QStringLiteral(" 1.0000000000000E-03 0.0000000000000E+00")));
    QVERIFY(deck.contains(QStringLiteral("/PART/1")));
    QVERIFY(deck.contains(QStringLiteral("/TRUSS/1")));
    QVERIFY(deck.contains(QStringLiteral("   111 000         0         1")));
    QVERIFY(deck.contains(QStringLiteral("   011 000         0         2")));
    QVERIFY(deck.contains(QStringLiteral("   001 000         0         3")));
    QVERIFY(deck.contains(QStringLiteral("/CLOAD/1")));
    QVERIFY(deck.contains(QStringLiteral("-1.0000000000000E+04")));
    QVERIFY(deck.endsWith(QStringLiteral("/END\n")));
}

void TASSolverTests::generatesMillimetreDeck()
{
    const TAS::TASProject project = makeMillimetreProject();
    QString deck;
    QString error;
    QVERIFY2(TAS::OpenRadiossDeck::generateStarter(project, &deck, &error), qPrintable(error));
    QVERIFY(deck.contains(QStringLiteral("                  Mg                  mm                   s")));
    QVERIFY(deck.contains(QStringLiteral(" 7.8500000000000E-09")));
    QVERIFY(deck.contains(QStringLiteral(" 2.0000000000000E+05")));
    QVERIFY(deck.contains(QStringLiteral(" 1.0000000000000E+03")));
    QVERIFY(deck.contains(QStringLiteral("4.0000000000000E+03")));

    QString engine;
    QVERIFY2(TAS::OpenRadiossDeck::generateEngine(project, project.solver, &engine, &error),
             qPrintable(error));
    QVERIFY(engine.contains(QStringLiteral("/DYREL")));
}

void TASSolverTests::generatesMultipleMaterialGroups()
{
    TAS::TASProject project = makeSampleProject();
    project.elements[2].E = 7.0e10;
    project.elements[2].A = 0.002;
    project.elements[2].nu = 0.25;
    QString deck;
    QString error;
    QVERIFY2(TAS::OpenRadiossDeck::generateStarter(project, &deck, &error), qPrintable(error));
    QVERIFY(deck.contains(QStringLiteral("/MAT/LAW1/2")));
    QVERIFY(deck.contains(QStringLiteral("/PROP/TYPE2/2")));
    QVERIFY(deck.contains(QStringLiteral("/PART/2")));
    QVERIFY(deck.contains(QStringLiteral("/TRUSS/2")));
    QVERIFY(deck.contains(QStringLiteral(" 7.0000000000000E+10")));
    QVERIFY(deck.contains(QStringLiteral(" 2.0000000000000E-03")));
    QVERIFY(deck.contains(QStringLiteral(" 7.0000000000000E+10 2.5000000000000E-01")));
}

void TASSolverTests::generatesEngineDecks()
{
    TAS::TASProject project = makeSampleProject();
    project.solver.relaxationPeriod = 0.0;
    project.solver.relaxationTime = 0.0;
    double period = 0.0;
    double stopTime = 0.0;
    QString error;
    QVERIFY2(TAS::OpenRadiossDeck::estimateRelaxation(project, project.solver, &period, &stopTime, &error),
             qPrintable(error));
    QVERIFY(period > 0.0);
    QVERIFY(std::fabs(stopTime - 20.0 * period) < 1.0e-12 * stopTime);

    QString deck;
    QVERIFY2(TAS::OpenRadiossDeck::generateEngine(project, project.solver, &deck, &error), qPrintable(error));
    QVERIFY(deck.startsWith(QStringLiteral("#RADIOSS ENGINE")));
    QVERIFY(deck.contains(QStringLiteral("/RUN/TAS_TRUSS/1")));
    QVERIFY(deck.contains(QStringLiteral("/DYREL")));
    QVERIFY(deck.contains(QStringLiteral("/OUTP/VECT/DIS")));
    QVERIFY(deck.contains(QStringLiteral(" 1.0000000000000E+00")));

    project.solver.analysisMethod = QStringLiteral("implicit-linear");
    QVERIFY2(TAS::OpenRadiossDeck::generateEngine(project, project.solver, &deck, &error), qPrintable(error));
    QVERIFY(deck.contains(QStringLiteral("/IMPL/LINEAR")));
    QVERIFY(deck.contains(QStringLiteral("/IMPL/SOLVER/2")));
    QVERIFY(!deck.contains(QStringLiteral("/DYREL")));

    project.solver.analysisMethod = QStringLiteral("invalid-method");
    QVERIFY(!TAS::OpenRadiossDeck::generateEngine(project, project.solver, &deck, &error));
    QVERIFY(!error.isEmpty());
}

void TASSolverTests::parsesDisplacementOutput()
{
    const QString text = QStringLiteral(
        "#RADIOSS OUTPUT FILE V21 test\n"
        "/GLOBAL\n"
        "#FORMAT: (1P5E16.9)\n"
        " 2.000000000E+00 0.000000000E+00 0.000000000E+00 0.000000000E+00 0.000000000E+00\n"
        "/NODAL     /VECTOR    /COORDINATE\n"
        " Coordinates\n"
        "         1 0.0000000000000E+00 0.0000000000000E+00 0.0000000000000E+00\n"
        "         2 4.0000000000000E+00 0.0000000000000E+00 0.0000000000000E+00\n"
        "         3 2.0000000000000E+00 3.0000000000000E+00 0.0000000000000E+00\n"
        "/NODAL     /VECTOR    /DISPLACEME\n"
        " Displacement\n"
        "#FORMAT: (I10,1P3E20.13)\n"
        "# USRNOD               X               Y               Z\n"
        "         2 6.6677228819710E-05 0.0000000000000E+00 0.0000000000000E+00\n"
        "         3 3.3338392831589E-05-1.5241821292994E-04 0.0000000000000E+00\n"
        "         1 0.0000000000000E+00 0.0000000000000E+00 0.0000000000000E+00\n"
        "/ENDDATA\n");

    QVector<TAS::NodeResult> results;
    double time = 0.0;
    QString error;
    QVERIFY2(TAS::OpenRadiossResult::parseStyText(text, results, &time, &error), qPrintable(error));
    QCOMPARE(results.size(), 3);
    QCOMPARE(results[0].nodeId, 2);
    QVERIFY(std::fabs(results[0].ux - 6.6677228819710e-05) < 1.0e-18);
    QCOMPARE(results[1].nodeId, 3);
    QVERIFY(results[1].uy < 0.0);
    QVERIFY(std::fabs(time - 2.0) < 1.0e-12);

    QVERIFY(!TAS::OpenRadiossResult::parseStyText(
        QStringLiteral("/NODAL /VECTOR /COORDINATE\n 1 0 0 0\n"), results, &time, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!TAS::OpenRadiossResult::parseStyText(
        QStringLiteral("/NODAL /VECTOR /DISPLACEME\n Displacement\n 2 1.0\n"), results, &time, &error));
}

void TASSolverTests::computesAxialForces()
{
    const TAS::TASProject project = makeSampleProject();
    const QVector<TAS::NodeResult> nodeResults = {
        {1, 0.0, 0.0},
        {2, 6.6666666666667e-05, 0.0},
        {3, 3.3333333333333e-05, -1.5243e-04},
    };
    QVector<TAS::ElementResult> elementResults;
    QString error;
    QVERIFY2(TAS::OpenRadiossResult::buildResults(project, nodeResults, elementResults, &error),
             qPrintable(error));
    QCOMPARE(elementResults.size(), 3);
    QCOMPARE(elementResults[0].elementId, 1);
    QVERIFY(std::fabs(elementResults[0].axialForce - 3333.333333) < 0.1);
    QVERIFY(elementResults[1].axialForce < 0.0);
    QVERIFY(std::fabs(elementResults[1].axialForce - (-6009.589744)) < 0.2);
    QVERIFY(std::fabs(elementResults[2].axialForce - (-6009.589744)) < 0.2);

    QVector<TAS::NodeResult> incomplete = nodeResults;
    incomplete.removeLast();
    QVERIFY(!TAS::OpenRadiossResult::buildResults(project, incomplete, elementResults, &error));
}

void TASSolverTests::serviceRunsFakeSolver()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    qputenv("TAS_FAKE_MODE", "ok");

    TAS::ProjectManager manager;
    manager.newProject(QStringLiteral("假求解器集成测试"));
    TAS::TASProject project = makeSampleProject();
    project.solver.workingDirectory = dir.path();
    manager.mutableProject() = project;

    TAS::SolverService service(manager);
    QSignalSpy spy(&service, &TAS::SolverService::finished);
    QString error;
    QVERIFY2(service.start(&error), qPrintable(error));
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 30000);
    const bool success = spy.at(0).at(0).toBool();
    QVERIFY2(success, qPrintable(spy.at(0).at(1).toString()));
    QCOMPARE(service.state(), TAS::SolverService::State::Succeeded);
    QCOMPARE(manager.project().nodeResults.size(), 3);
    QCOMPARE(manager.project().elementResults.size(), 3);
    QVERIFY(QFile::exists(QDir(dir.path()).filePath(QStringLiteral("tas_model_0000.rad"))));
    QVERIFY(QFile::exists(QDir(dir.path()).filePath(QStringLiteral("tas_model_0001.rad"))));
    QVERIFY(QDir(QDir(dir.path()).filePath(QStringLiteral("radioss_tmp"))).exists());
    QFile environmentReport(QDir(dir.path()).filePath(QStringLiteral("tas_fake_environment.txt")));
    QVERIFY(environmentReport.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString environmentText = QString::fromUtf8(environmentReport.readAll());
    QVERIFY(environmentText.contains(QStringLiteral("TEMP=")));
    QVERIFY(environmentText.contains(QStringLiteral("TMP=")));
    QVERIFY(environmentText.contains(QStringLiteral("radioss_tmp")));
    QVERIFY(QFile::exists(service.lastResultFile()));
    QVERIFY(QFile::exists(service.lastLogFile()));
    QVERIFY2(QFile::exists(service.lastStructuredLogFile()),
             qPrintable(service.lastStructuredLogFile()));
    QVERIFY(service.lastResultFile().endsWith(QStringLiteral(".tasres")));

    QFile structured(service.lastStructuredLogFile());
    QVERIFY(structured.open(QIODevice::ReadOnly | QIODevice::Text));
    const QList<QByteArray> rawLines = structured.readAll().split('\n');
    QJsonObject lastEntry;
    for (const QByteArray& rawLine : rawLines)
    {
        const QByteArray line = rawLine.trimmed();
        if (line.isEmpty())
            continue;
        const QJsonObject object = QJsonDocument::fromJson(line).object();
        if (!object.isEmpty())
            lastEntry = object;
    }
    QCOMPARE(lastEntry.value(QStringLiteral("level")).toString(), QStringLiteral("info"));
    QCOMPARE(lastEntry.value(QStringLiteral("code")).toString(), QStringLiteral("SOLVER_RUN_OK"));
    const QJsonObject details =
        QJsonDocument::fromJson(lastEntry.value(QStringLiteral("details")).toString().toUtf8()).object();
    QCOMPARE(details.value(QStringLiteral("solver")).toString(), QStringLiteral("OpenRadioss"));
    QCOMPARE(details.value(QStringLiteral("exitCode")).toInt(), 0);
    QVERIFY(details.value(QStringLiteral("normalExit")).toBool());
    QVERIFY(details.value(QStringLiteral("command")).toString().contains(QStringLiteral("tas_model_0000.rad")));
    QVERIFY(details.value(QStringLiteral("command")).toString().contains(QStringLiteral("tas_model_0001.rad")));
}

void TASSolverTests::unifiedQualityValidatorBlocksMechanism()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    TAS::ProjectManager manager;
    manager.newProject(QStringLiteral("机构校验测试"));
    TAS::TASProject project = makeSampleProject();
    project.solver.workingDirectory = dir.path();
    project.boundaryConditions = {{1, false, true}};
    manager.mutableProject() = project;

    TAS::SolverService service(manager);
    QSignalSpy spy(&service, &TAS::SolverService::finished);
    QString error;
    QVERIFY(!service.start(&error));
    QVERIFY2(error.contains(QStringLiteral("STRUCTURE_SINGULAR_OR_MECHANISM")), qPrintable(error));
    QCOMPARE(service.state(), TAS::SolverService::State::Failed);
    QCOMPARE(spy.count(), 1);
    QVERIFY(!spy.at(0).at(0).toBool());
    QVERIFY(!QFile::exists(QDir(dir.path()).filePath(QStringLiteral("tas_model_0000.rad"))));
}

void TASSolverTests::serviceReportsFailures()
{
    for (const QString& mode : {QStringLiteral("starter-fail"), QStringLiteral("engine-fail"),
                                QStringLiteral("engine-no-normal"), QStringLiteral("engine-no-output"),
                                QStringLiteral("engine-bad-output")})
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        qputenv("TAS_FAKE_MODE", mode.toLatin1());

        TAS::ProjectManager manager;
        manager.newProject(QStringLiteral("失败测试 %1").arg(mode));
        TAS::TASProject project = makeSampleProject();
        project.solver.workingDirectory = dir.path();
        project.solver.timeoutSeconds = 30;
        manager.mutableProject() = project;

        TAS::SolverService service(manager);
        QSignalSpy spy(&service, &TAS::SolverService::finished);
        QString error;
        const bool started = service.start(&error);
        if (!started)
        {
            QVERIFY(!error.isEmpty());
            continue;
        }
        QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 30000);
        QVERIFY2(!spy.at(0).at(0).toBool(), qPrintable(mode));
        QCOMPARE(service.state(), TAS::SolverService::State::Failed);
        QVERIFY(!service.lastError().isEmpty());
        QVERIFY2(QFile::exists(service.lastStructuredLogFile()),
                 qPrintable(service.lastStructuredLogFile()));
    }
    qputenv("TAS_FAKE_MODE", "ok");
}

void TASSolverTests::serviceCancels()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    qputenv("TAS_FAKE_MODE", "hang");

    TAS::ProjectManager manager;
    manager.newProject(QStringLiteral("取消测试"));
    TAS::TASProject project = makeSampleProject();
    project.solver.workingDirectory = dir.path();
    project.solver.timeoutSeconds = 30;
    manager.mutableProject() = project;

    TAS::SolverService service(manager);
    QSignalSpy spy(&service, &TAS::SolverService::finished);
    QString error;
    QVERIFY2(service.start(&error), qPrintable(error));
    QTRY_COMPARE_WITH_TIMEOUT(service.state(), TAS::SolverService::State::RunningStarter, 5000);
    service.cancel();
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 10000);
    QCOMPARE(service.state(), TAS::SolverService::State::Cancelled);
    QVERIFY(!spy.at(0).at(0).toBool());
    qputenv("TAS_FAKE_MODE", "ok");
}

void TASSolverTests::serviceTimesOut()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    qputenv("TAS_FAKE_MODE", "hang");

    TAS::ProjectManager manager;
    manager.newProject(QStringLiteral("超时测试"));
    TAS::TASProject project = makeSampleProject();
    project.solver.workingDirectory = dir.path();
    project.solver.timeoutSeconds = 1;
    manager.mutableProject() = project;

    TAS::SolverService service(manager);
    QSignalSpy spy(&service, &TAS::SolverService::finished);
    QString error;
    QVERIFY2(service.start(&error), qPrintable(error));
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 10000);
    QCOMPARE(service.state(), TAS::SolverService::State::Failed);
    QVERIFY(service.lastError().contains(QStringLiteral("超时")));
    qputenv("TAS_FAKE_MODE", "ok");
}

void TASSolverTests::pageCanBeRegistered()
{
    TAS::MainWindow window;
    auto* page = new TAS::SolverPage(*window.projectManager(), &window);
    QVERIFY(window.registerModulePage(QString::fromLatin1(TAS::ModuleKeys::Solver), page));
    QCOMPARE(window.modulePage(QString::fromLatin1(TAS::ModuleKeys::Solver)), page);
    QVERIFY(page->findChild<QLineEdit*>(QStringLiteral("solverStarterPath")) != nullptr);
    QVERIFY(page->findChild<QLineEdit*>(QStringLiteral("solverInputFileName")) != nullptr);
}

void TASSolverTests::captureSolverScreenshot()
{
    const QString shotDir = qEnvironmentVariable("TAS_SHOT_DIR");
    if (shotDir.isEmpty())
        QSKIP("未设置 TAS_SHOT_DIR，跳过求解页面截图。");
    QVERIFY(QDir().mkpath(shotDir));

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    qputenv("TAS_FAKE_MODE", "ok");

    TAS::MainWindow window;
    TAS::TASProject project = makeSampleProject();
    project.solver.workingDirectory = dir.path();
    window.projectManager()->mutableProject() = project;
    auto* page = new TAS::SolverPage(*window.projectManager(), &window);
    QVERIFY(window.registerModulePage(QString::fromLatin1(TAS::ModuleKeys::Solver), page));
    window.showModulePage(QString::fromLatin1(TAS::ModuleKeys::Solver));
    window.resize(1360, 860);
    window.show();

    QSignalSpy spy(page->service(), &TAS::SolverService::finished);
    QString error;
    QVERIFY2(page->service()->start(&error), qPrintable(error));
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 30000);
    QVERIFY2(spy.at(0).at(0).toBool(), qPrintable(spy.at(0).at(1).toString()));
    QTest::qWait(200);
    const QString path = QDir(shotDir).filePath(QStringLiteral("成员5_求解设置_求解完成.png"));
    QVERIFY2(window.grab().save(path), qPrintable(path));
}

void TASSolverTests::realSolverIfAvailable()
{
    const QString starter = qEnvironmentVariable("TAS_OPENRADIOSS_STARTER");
    const QString engine = qEnvironmentVariable("TAS_OPENRADIOSS_ENGINE");
    if (starter.isEmpty() || engine.isEmpty())
        QSKIP("未设置 TAS_OPENRADIOSS_STARTER / TAS_OPENRADIOSS_ENGINE，跳过真实求解器验证。");

    for (const bool millimetre : {false, true})
    {
        QTemporaryDir dir;
        const QString persistentBase = qEnvironmentVariable("TAS_REAL_WORKDIR");
        QString workDirectory;
        if (persistentBase.isEmpty())
        {
            QVERIFY(dir.isValid());
            workDirectory = dir.path();
        }
        else
        {
            workDirectory = QDir(persistentBase).filePath(
                millimetre ? QStringLiteral("mm-N-MPa") : QStringLiteral("m-N-Pa"));
            QVERIFY(QDir().mkpath(workDirectory));
        }
        TAS::ProjectManager manager;
        manager.newProject(QStringLiteral("真实求解器验证"));
        TAS::TASProject project = millimetre ? makeMillimetreProject() : makeSampleProject();
        project.solver.executablePath = starter;
        project.solver.enginePath = engine;
        project.solver.workingDirectory = workDirectory;
        project.solver.outputFileName = millimetre ? QStringLiteral("tas_results_mm.tasres")
                                                   : QStringLiteral("tas_results_m.tasres");
        project.solver.timeoutSeconds = 180;
        manager.mutableProject() = project;

        TAS::SolverService service(manager);
        QSignalSpy spy(&service, &TAS::SolverService::finished);
        QString error;
        QVERIFY2(service.start(&error), qPrintable(error));
        QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 180000);
        const bool success = spy.at(0).at(0).toBool();
        QVERIFY2(success, qPrintable(spy.at(0).at(1).toString()));

        const TAS::TASProject& solved = manager.project();
        const double expectedUx2 = millimetre ? 6.6666666666667e-2 : 6.6666666666667e-5;
        const double expectedUy3 = millimetre ? -1.5243e-1 : -1.5243e-4;
        QHash<int, TAS::NodeResult> byNode;
        for (const TAS::NodeResult& result : solved.nodeResults)
            byNode.insert(result.nodeId, result);
        QVERIFY(byNode.contains(2));
        QVERIFY(byNode.contains(3));
        QVERIFY(std::fabs(byNode.value(2).ux - expectedUx2) <= 1.0e-3 * std::fabs(expectedUx2));
        QVERIFY(std::fabs(byNode.value(3).uy - expectedUy3) <= 1.0e-2 * std::fabs(expectedUy3));
        QVERIFY(solved.elementResults.size() == 3);
        qInfo() << "TAS real solver case" << (millimetre ? "mm-N-MPa" : "m-N-Pa")
                << "node2.ux" << byNode.value(2).ux
                << "node3.ux" << byNode.value(3).ux
                << "node3.uy" << byNode.value(3).uy
                << "result" << service.lastResultFile();
    }
}

QTEST_MAIN(TASSolverTests)

#include "TASSolverTests.moc"
