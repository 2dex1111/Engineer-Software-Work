#include <QtTest>
#include <QJsonArray>
#include <QTemporaryDir>
#include <limits>

#include "Common/ProjectManager.h"
#include "Load/LoadConditionService.h"
#include "Load/LoadMath.h"

using namespace TAS;

namespace
{
    void setup(ProjectManager& m)
    {
        m.newProject(QStringLiteral("M4 测试"), {}, QStringLiteral("m-N-Pa"), false);
        auto& p = m.mutableProject();
        p.nodes = {{1,0,0},{2,4,0},{3,2,3}};
        p.elements = {{1,1,2,1,1},{2,2,3,1,1},{3,3,1,1,1}};
    }
}

class TASLoadTests : public QObject
{
    Q_OBJECT
private slots:
    void loadCrud();
    void invalidLoad();
    void caseManagement();
    void boundaryCrud();
    void constraintRisks();
    void allCaseValidation();
    void persistenceAndMigration();
    void invalidCaseMetadata();
};

void TASLoadTests::loadCrud()
{
    ProjectManager m; setup(m);
    LoadConditionService service(m);
    QSignalSpy spy(&m, &ProjectManager::projectChanged);
    m.mutableProject().nodeResults = {{3,0.1,0.2}};
    QVERIFY(service.setLoad(-1, {3, 0, -10000}));
    QCOMPARE(m.project().loads.at(0).fy, -10000.0);
    QVERIFY(m.isModified());
    QVERIFY(m.project().nodeResults.isEmpty());
    QCOMPARE(spy.count(), 1);
    QVERIFY(service.setLoad(0, {3, 5000, 2500}));
    QCOMPARE(m.project().loads.at(0).fx, 5000.0);
    QVERIFY(service.setLoad(-1, {2,-1,0}));
    QCOMPARE(m.project().loads.size(), 2);
    QVERIFY(service.removeLoad(0));
    QCOMPARE(m.project().loads.at(0).nodeId, 2);
}

void TASLoadTests::invalidLoad()
{
    ProjectManager m; setup(m);
    LoadConditionService service(m);
    QString error;
    QSignalSpy spy(&m, &ProjectManager::projectChanged);
    QVERIFY(!service.setLoad(-1, {99, 1, 0}, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!service.setLoad(-1, {1, 0, 0}, &error));
    QVERIFY(!service.setLoad(-1, {1, std::numeric_limits<double>::infinity(), 0}, &error));
    QVERIFY(!service.setLoad(-1, {1, std::numeric_limits<double>::quiet_NaN(), 1}, &error));
    QVERIFY(!service.setLoad(0, {1, 1, 0}, &error));
    QVERIFY(!service.removeLoad(0, &error));
    QVERIFY(!m.isModified());
    QCOMPARE(spy.count(), 0);
    QVERIFY(service.setLoad(-1, {1, 1, 0}));
    QVERIFY(!service.setLoad(-1, {1, 0, 1}, &error));
    QCOMPARE(m.project().loads.at(0).fx, 1.0);
}

void TASLoadTests::caseManagement()
{
    ProjectManager m; setup(m);
    LoadConditionService service(m);
    QVERIFY(service.setLoad(-1,{3,0,-10000}));
    QVERIFY(service.setBoundary(-1,{1,true,true}));
    QVERIFY(service.createCase(QStringLiteral("风荷载")));
    QVERIFY(m.project().loads.isEmpty());
    QCOMPARE(m.project().boundaryConditions.size(), 1);
    QVERIFY(service.setLoad(-1,{3,5000,0}));
    QVERIFY(service.renameActiveCase(QStringLiteral("风工况")));
    QVERIFY(!service.createCase(QStringLiteral(" ")));
    QVERIFY(!service.createCase(QStringLiteral("默认工况")));
    QVERIFY(!service.renameActiveCase(QStringLiteral("默认工况")));
    QVERIFY(!service.switchCase(QStringLiteral("不存在")));
    m.mutableProject().elementResults = {{1,10}};
    QVERIFY(service.switchCase(QStringLiteral("默认工况")));
    QVERIFY(m.project().elementResults.isEmpty());
    QCOMPARE(m.project().loads.at(0).fy, -10000.0);
    QVERIFY(service.switchCase(QStringLiteral("风工况")));
    QCOMPARE(m.project().loads.at(0).fx, 5000.0);
    QCOMPARE(m.project().loads.at(0).fy, 0.0);
    QVERIFY(service.removeActiveCase());
    QCOMPARE(m.project().activeLoadCaseName, QStringLiteral("默认工况"));
    QCOMPARE(m.project().loads.at(0).fy, -10000.0);
    QVERIFY(!service.removeActiveCase());
}

void TASLoadTests::boundaryCrud()
{
    ProjectManager m; setup(m);
    LoadConditionService service(m);
    QVERIFY(!service.setBoundary(-1,{99,true,true}));
    QVERIFY(!service.setBoundary(-1,{1,false,false}));
    QVERIFY(service.setBoundary(-1,{1,true,true}));
    QVERIFY(!service.setBoundary(-1,{1,false,true}));
    QVERIFY(service.setBoundary(-1,{2,false,true}));
    QVERIFY(service.setBoundary(1,{2,true,false}));
    QVERIFY(m.project().boundaryConditions.at(1).fixX);
    QVERIFY(!m.project().boundaryConditions.at(1).fixY);
    QVERIFY(service.removeBoundary(0));
    QCOMPARE(m.project().boundaryConditions.at(0).nodeId, 2);
    QVERIFY(!service.removeBoundary(8));
}

void TASLoadTests::constraintRisks()
{
    ProjectManager m; setup(m);
    LoadConditionService service(m);
    QVERIFY(!LoadConditionService::validateBoundaries(m.project()).isEmpty());
    QVERIFY(service.setBoundary(-1,{1,true,true}));
    QVERIFY(!LoadConditionService::validateBoundaries(m.project()).isEmpty());
    QVERIFY(service.setBoundary(-1,{2,true,false}));
    QVERIFY(!LoadConditionService::validateBoundaries(m.project()).isEmpty());
    QVERIFY(service.setBoundary(1,{2,false,true}));
    QVERIFY(LoadConditionService::validateBoundaries(m.project()).isEmpty());
    m.mutableProject().nodes.append({4,8,0});
    m.mutableProject().nodes.append({5,9,0});
    m.mutableProject().elements.append({4,4,5,1,1});
    QVERIFY(!LoadConditionService::validateBoundaries(m.project()).isEmpty());
    QVERIFY(service.setBoundary(-1,{4,true,true}));
    QVERIFY(service.setBoundary(-1,{5,false,true}));
    QVERIFY(LoadConditionService::validateBoundaries(m.project()).isEmpty());
}

void TASLoadTests::allCaseValidation()
{
    ProjectManager m; setup(m);
    LoadConditionService service(m);
    QVERIFY(service.setBoundary(-1,{1,true,true}));
    QVERIFY(service.setBoundary(-1,{2,false,true}));
    QVERIFY(service.setLoad(-1,{3,0,-10000}));
    QVERIFY(service.createCase(QStringLiteral("风")));
    QVERIFY(service.setLoad(-1,{2,2000,0}));
    QVERIFY(LoadConditionService::validateAllCases(m.project()).isEmpty());
    m.mutableProject().inactiveLoadCases[0].loads[0].nodeId = 99;
    QVERIFY(LoadConditionService::validateActiveCase(m.project()).isEmpty());
    const auto errors = LoadConditionService::validateAllCases(m.project());
    QVERIFY(errors.join(QLatin1Char('\n')).contains(QStringLiteral("[默认工况]")));
    QVERIFY(errors.join(QLatin1Char('\n')).contains(QStringLiteral("99")));
}

void TASLoadTests::persistenceAndMigration()
{
    ProjectManager m; setup(m);
    LoadConditionService service(m);
    QVERIFY(service.setLoad(-1,{3,0,-10000}));
    QVERIFY(service.setBoundary(-1,{1,true,true}));
    auto v1 = m.project().toJson();
    QCOMPARE(v1.value(QStringLiteral("version")).toInt(), 1);
    v1.insert(QStringLiteral("version"), 1);
    v1.remove(QStringLiteral("inactiveLoadCases"));
    v1.remove(QStringLiteral("activeLoadCaseName"));
    TASProject old;
    QString error;
    QVERIFY2(TASProject::fromJson(v1, old, &error), qPrintable(error));
    QCOMPARE(old.activeLoadCaseName, QStringLiteral("默认工况"));
    QCOMPARE(old.loads.at(0).fy, -10000.0);
    QVERIFY(service.createCase(QStringLiteral("风荷载")));
    QVERIFY(service.setLoad(-1,{3,5000,0}));
    QCOMPARE(m.project().toJson().value(QStringLiteral("version")).toInt(), 2);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QString path = dir.filePath(QStringLiteral("cases.tasproj"));
    QVERIFY2(m.saveProjectAs(path, &error), qPrintable(error));
    ProjectManager reopened;
    QVERIFY2(reopened.openProject(path,&error), qPrintable(error));
    QCOMPARE(reopened.project().activeLoadCaseName, QStringLiteral("风荷载"));
    QCOMPARE(reopened.project().loads.at(0).fx, 5000.0);
    QCOMPARE(reopened.project().inactiveLoadCases.size(), 1);
    QCOMPARE(reopened.project().inactiveLoadCases[0].loads.at(0).fy, -10000.0);
    QCOMPARE(reopened.project().boundaryConditions.size(), 1);
}

void TASLoadTests::invalidCaseMetadata()
{
    TASProject p, out;
    p.inactiveLoadCases = {{QStringLiteral("默认工况"), {}}};
    QString error;
    QVERIFY(!TASProject::fromJson(p.toJson(), out, &error));
    TASProject named;
    named.activeLoadCaseName = QStringLiteral("风工况");
    auto json = named.toJson();
    json.remove(QStringLiteral("inactiveLoadCases"));
    QVERIFY(!TASProject::fromJson(json, out, &error));
}

QTEST_GUILESS_MAIN(TASLoadTests)
#include "TASLoadTests.moc"
