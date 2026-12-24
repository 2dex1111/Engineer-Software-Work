#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>
#include <limits>

#include "Quality/AppLogger.h"
#include "Quality/ErrorHandler.h"
#include "Quality/InputValidator.h"

namespace
{
    TAS::TASProject validProject()
    {
        TAS::TASProject project;
        project.name = QStringLiteral("三杆三角桁架");
        project.unitSystem = QStringLiteral("m-N-Pa");
        project.solver.executablePath = QStringLiteral("C:/OpenRadioss/exec/starter_win64.exe");
        project.solver.workingDirectory = QStringLiteral("C:/work/tas");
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

    QStringList codes(const QVector<TAS::ValidationIssue>& issues)
    {
        QStringList result;
        for (const TAS::ValidationIssue& issue : issues)
            result.append(issue.code);
        return result;
    }

    bool containsIssue(const QVector<TAS::ValidationIssue>& issues, const QString& code)
    {
        for (const TAS::ValidationIssue& issue : issues)
        {
            if (issue.code == code)
                return true;
        }
        return false;
    }
}

class TASQualityTests : public QObject
{
    Q_OBJECT
private slots:
    void validTrussPasses();
    void emptyModelReportsMissingNodesAndElements();
    void invalidNodeIdsAndCoordinatesAreReported();
    void invalidElementReferencesAndGeometryAreReported();
    void invalidMaterialSectionIsReported();
    void invalidLoadsAndInactiveCasesAreReported();
    void invalidBoundariesAreReported();
    void insufficientSupportIsDetected();
    void internalMechanismIsDetectedByStiffnessRank();
    void addedDiagonalStabilizesMechanism();
    void disconnectedUnsupportedComponentIsDetected();
    void solverConfigurationAndUnitsAreValidated();
    void acceptsOpenCourantAndAutoResolvedSettings();
    void rejectsInvalidSolverRuntimeParameters();
    void filesystemPathsCanBeCheckedWhenRequested();
    void issueKeysAreStable();
    void errorHandlerFormatsAndLimitsIssues();
    void loggerKeepsMemoryEntriesAndLevels();
    void loggerAppendsJsonLinesToDailyFile();
    void solverRunLogCapturesStateAndTruncatesStreams();
    void loggerDiskFailureKeepsMemoryEntry();
};

void TASQualityTests::validTrussPasses()
{
    QVector<TAS::ValidationIssue> issues;
    QVERIFY2(TAS::InputValidator::canSolve(validProject(), &issues), qPrintable(codes(issues).join(',')));
    QVERIFY(issues.isEmpty());
    QVERIFY(!TAS::InputValidator::hasErrors(issues));
}

void TASQualityTests::emptyModelReportsMissingNodesAndElements()
{
    TAS::TASProject project = validProject();
    project.nodes.clear();
    project.elements.clear();
    project.loads.clear();
    project.boundaryConditions.clear();
    const auto issues = TAS::InputValidator::validate(project);
    QVERIFY(containsIssue(issues, QStringLiteral("MODEL_NO_NODES")));
    QVERIFY(containsIssue(issues, QStringLiteral("MODEL_NO_ELEMENTS")));
    QVERIFY(TAS::InputValidator::hasErrors(issues));
}

void TASQualityTests::invalidNodeIdsAndCoordinatesAreReported()
{
    TAS::TASProject project = validProject();
    project.nodes[0].id = 0;
    project.nodes[1].id = 2;
    project.nodes[2].id = 2;
    project.nodes[0].x = std::numeric_limits<double>::quiet_NaN();
    const auto issues = TAS::InputValidator::validate(project);
    QVERIFY(containsIssue(issues, QStringLiteral("NODE_INVALID_ID")));
    QVERIFY(containsIssue(issues, QStringLiteral("NODE_DUPLICATE_ID")));
    QVERIFY(containsIssue(issues, QStringLiteral("NODE_NONFINITE_COORDINATE")));
}

void TASQualityTests::invalidElementReferencesAndGeometryAreReported()
{
    TAS::TASProject project = validProject();
    project.elements[0].node2 = 99;
    project.elements[1].node2 = project.elements[1].node1;
    project.elements[2].node1 = 1;
    project.elements[2].node2 = 1;
    auto issues = TAS::InputValidator::validate(project);
    QVERIFY(containsIssue(issues, QStringLiteral("ELEMENT_UNKNOWN_NODE")));
    QVERIFY(containsIssue(issues, QStringLiteral("ELEMENT_SELF_LOOP")));

    project = validProject();
    project.nodes[1] = {2, 0.0, 0.0};
    issues = TAS::InputValidator::validate(project);
    QVERIFY(containsIssue(issues, QStringLiteral("ELEMENT_ZERO_LENGTH")));

    project = validProject();
    project.elements[1].id = project.elements[0].id;
    issues = TAS::InputValidator::validate(project);
    QVERIFY(containsIssue(issues, QStringLiteral("ELEMENT_DUPLICATE_ID")));
}

void TASQualityTests::invalidMaterialSectionIsReported()
{
    TAS::TASProject project = validProject();
    project.elements[0].E = 0.0;
    project.elements[1].A = -0.1;
    project.elements[2].E = std::numeric_limits<double>::infinity();
    project.elements[0].nu = 0.5;
    project.elements[1].nu = -1.0;
    const auto issues = TAS::InputValidator::validate(project);
    int count = 0;
    int nuCount = 0;
    for (const auto& issue : issues)
    {
        if (issue.code == QStringLiteral("MATERIAL_INVALID_EA") &&
            issue.category == TAS::IssueCategory::MaterialSection)
            ++count;
        if (issue.code == QStringLiteral("MATERIAL_INVALID_NU") &&
            issue.category == TAS::IssueCategory::MaterialSection)
            ++nuCount;
    }
    QCOMPARE(count, 3);
    QCOMPARE(nuCount, 2);
}

void TASQualityTests::invalidLoadsAndInactiveCasesAreReported()
{
    TAS::TASProject project = validProject();
    project.loads = {
        {99, std::numeric_limits<double>::quiet_NaN(), 0.0},
        {3, 0.0, 0.0},
        {3, 10.0, 0.0},
    };
    project.inactiveLoadCases = {
        {QString(), {{1, 1.0, 0.0}}},
        {QStringLiteral("默认工况"), {{2, 0.0, -1.0}}},
        {QStringLiteral("默认工况"), {{2, 0.0, -1.0}}},
    };
    const auto issues = TAS::InputValidator::validate(project);
    QVERIFY(containsIssue(issues, QStringLiteral("LOAD_UNKNOWN_NODE")));
    QVERIFY(containsIssue(issues, QStringLiteral("LOAD_NONFINITE_VALUE")));
    QVERIFY(containsIssue(issues, QStringLiteral("LOAD_ZERO_VECTOR")));
    QVERIFY(containsIssue(issues, QStringLiteral("LOAD_DUPLICATE_NODE")));
    QVERIFY(containsIssue(issues, QStringLiteral("LOAD_EMPTY_CASE_NAME")));
    QVERIFY(containsIssue(issues, QStringLiteral("LOAD_DUPLICATE_CASE_NAME")));

    TAS::TASProject emptyCase = validProject();
    emptyCase.loads.clear();
    const auto emptyCaseIssues = TAS::InputValidator::validate(emptyCase);
    QVERIFY(containsIssue(emptyCaseIssues, QStringLiteral("LOAD_NO_ACTIVE_LOADS")));
    QVERIFY(TAS::InputValidator::hasErrors(emptyCaseIssues));
}

void TASQualityTests::invalidBoundariesAreReported()
{
    TAS::TASProject project = validProject();
    project.boundaryConditions = {
        {99, true, false},
        {1, true, true},
        {1, false, false},
    };
    const auto issues = TAS::InputValidator::validate(project);
    QVERIFY(containsIssue(issues, QStringLiteral("BOUNDARY_UNKNOWN_NODE")));
    QVERIFY(containsIssue(issues, QStringLiteral("BOUNDARY_DUPLICATE_NODE")));
    QVERIFY(containsIssue(issues, QStringLiteral("BOUNDARY_NO_RESTRAINT")));
}

void TASQualityTests::insufficientSupportIsDetected()
{
    TAS::TASProject project = validProject();
    project.boundaryConditions = {{1, false, true}};
    const auto issues = TAS::InputValidator::validate(project);
    QVERIFY(containsIssue(issues, QStringLiteral("STRUCTURE_SINGULAR_OR_MECHANISM")));
    QVERIFY(!containsIssue(issues, QStringLiteral("BOUNDARY_UNKNOWN_NODE")));
}

void TASQualityTests::internalMechanismIsDetectedByStiffnessRank()
{
    TAS::TASProject project = validProject();
    project.nodes = {{1, 0.0, 0.0}, {2, 1.0, 0.0}, {3, 1.0, 1.0}, {4, 0.0, 1.0}};
    project.elements = {
        {1, 1, 2, 1.0e8, 0.01},
        {2, 2, 3, 1.0e8, 0.01},
        {3, 3, 4, 1.0e8, 0.01},
        {4, 4, 1, 1.0e8, 0.01},
    };
    project.loads = {{3, 0.0, -100.0}};
    project.boundaryConditions = {{1, true, true}, {2, false, true}};
    const auto issues = TAS::InputValidator::validate(project);
    QVERIFY(containsIssue(issues, QStringLiteral("STRUCTURE_SINGULAR_OR_MECHANISM")));
}

void TASQualityTests::addedDiagonalStabilizesMechanism()
{
    TAS::TASProject project = validProject();
    project.nodes = {{1, 0.0, 0.0}, {2, 1.0, 0.0}, {3, 1.0, 1.0}, {4, 0.0, 1.0}};
    project.elements = {
        {1, 1, 2, 1.0e8, 0.01},
        {2, 2, 3, 1.0e8, 0.01},
        {3, 3, 4, 1.0e8, 0.01},
        {4, 4, 1, 1.0e8, 0.01},
        {5, 1, 3, 1.0e8, 0.01},
    };
    project.loads = {{3, 0.0, -100.0}};
    project.boundaryConditions = {{1, true, true}, {2, false, true}};
    const auto issues = TAS::InputValidator::validate(project);
    QVERIFY2(!containsIssue(issues, QStringLiteral("STRUCTURE_SINGULAR_OR_MECHANISM")),
             qPrintable(codes(issues).join(',')));
    QVERIFY(!TAS::InputValidator::hasErrors(issues));
}

void TASQualityTests::disconnectedUnsupportedComponentIsDetected()
{
    TAS::TASProject project = validProject();
    project.nodes += {{4, 10.0, 0.0}, {5, 14.0, 0.0}, {6, 12.0, 3.0}};
    project.elements += {
        {4, 4, 5, 2.0e11, 0.001},
        {5, 4, 6, 2.0e11, 0.001},
        {6, 5, 6, 2.0e11, 0.001},
    };
    const auto issues = TAS::InputValidator::validate(project);
    bool foundSecondComponent = false;
    for (const auto& issue : issues)
    {
        if (issue.code == QStringLiteral("STRUCTURE_SINGULAR_OR_MECHANISM") && issue.objectId == 4)
            foundSecondComponent = true;
    }
    QVERIFY(foundSecondComponent);
}

void TASQualityTests::solverConfigurationAndUnitsAreValidated()
{
    TAS::TASProject project = validProject();
    project.unitSystem = QStringLiteral("cm-kgf");
    project.solver.solverName = QStringLiteral("OtherSolver");
    project.solver.executablePath.clear();
    project.solver.workingDirectory.clear();
    project.solver.inputFileName = QStringLiteral("../input.rad");
    project.solver.outputFileName = QStringLiteral("result.txt");
    auto issues = TAS::InputValidator::validate(project);
    QVERIFY(containsIssue(issues, QStringLiteral("PROJECT_UNSUPPORTED_UNIT")));
    QVERIFY(containsIssue(issues, QStringLiteral("SOLVER_UNSUPPORTED_NAME")));
    QVERIFY(containsIssue(issues, QStringLiteral("SOLVER_EMPTY_EXECUTABLE")));
    QVERIFY(containsIssue(issues, QStringLiteral("SOLVER_EMPTY_WORKDIR")));
    QVERIFY(containsIssue(issues, QStringLiteral("SOLVER_INVALID_INPUT_FILE")));

    project = validProject();
    project.solver.outputFileName = project.solver.inputFileName;
    issues = TAS::InputValidator::validate(project);
    QVERIFY(containsIssue(issues, QStringLiteral("SOLVER_SAME_INPUT_OUTPUT")));
}

void TASQualityTests::acceptsOpenCourantAndAutoResolvedSettings()
{
    TAS::TASProject project = validProject();
    project.solver.solverName = QStringLiteral("OpenCourant");
    project.solver.executablePath.clear();
    project.solver.enginePath.clear();
    project.solver.workingDirectory.clear();
    project.solver.analysisMethod = QStringLiteral("dynamic-relaxation");
    project.solver.density = 0.0;
    project.solver.relaxationPeriod = 0.0;
    project.solver.relaxationTime = 0.0;
    project.solver.threads = 2;
    project.solver.timeoutSeconds = 60;

    TAS::ValidationOptions options;
    options.allowExecutableAutoDetection = true;
    options.allowDefaultWorkingDirectory = true;
    const auto issues = TAS::InputValidator::validate(project, options);
    QVERIFY2(issues.isEmpty(), qPrintable(codes(issues).join(',')));
}

void TASQualityTests::rejectsInvalidSolverRuntimeParameters()
{
    TAS::TASProject project = validProject();
    project.solver.analysisMethod = QStringLiteral("unknown-method");
    project.solver.threads = 0;
    project.solver.timeoutSeconds = 0;
    project.solver.density = -1.0;
    project.solver.relaxationPeriod = std::numeric_limits<double>::infinity();
    project.solver.relaxationTime = -1.0;
    const auto issues = TAS::InputValidator::validate(project);
    QVERIFY(containsIssue(issues, QStringLiteral("SOLVER_UNSUPPORTED_METHOD")));
    QVERIFY(containsIssue(issues, QStringLiteral("SOLVER_INVALID_THREADS")));
    QVERIFY(containsIssue(issues, QStringLiteral("SOLVER_INVALID_TIMEOUT")));
    QVERIFY(containsIssue(issues, QStringLiteral("SOLVER_INVALID_NUMERIC_PARAMETER")));
}

void TASQualityTests::filesystemPathsCanBeCheckedWhenRequested()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    TAS::TASProject project = validProject();
    project.solver.executablePath = directory.filePath(QStringLiteral("missing-solver.exe"));
    project.solver.workingDirectory = directory.filePath(QStringLiteral("missing-workdir"));
    TAS::ValidationOptions options;
    options.checkFilesystemPaths = true;
    auto issues = TAS::InputValidator::validate(project, options);
    QVERIFY(containsIssue(issues, QStringLiteral("SOLVER_EXECUTABLE_NOT_FOUND")));
    QVERIFY(containsIssue(issues, QStringLiteral("SOLVER_WORKDIR_NOT_FOUND")));

    project.solver.executablePath = QCoreApplication::applicationFilePath();
    project.solver.workingDirectory = directory.path();
    issues = TAS::InputValidator::validate(project, options);
    QVERIFY2(issues.isEmpty(), qPrintable(codes(issues).join(',')));
}

void TASQualityTests::issueKeysAreStable()
{
    QCOMPARE(TAS::InputValidator::severityKey(TAS::IssueSeverity::Error), QStringLiteral("error"));
    QCOMPARE(TAS::InputValidator::severityKey(TAS::IssueSeverity::Warning), QStringLiteral("warning"));
    QCOMPARE(TAS::InputValidator::categoryKey(TAS::IssueCategory::Structure), QStringLiteral("structure"));
    QCOMPARE(TAS::InputValidator::categoryKey(TAS::IssueCategory::MaterialSection),
             QStringLiteral("material-section"));
}

void TASQualityTests::errorHandlerFormatsAndLimitsIssues()
{
    TAS::ValidationIssue first;
    first.code = QStringLiteral("MODEL_NO_NODES");
    first.category = TAS::IssueCategory::Model;
    first.objectType = QStringLiteral("project");
    first.field = QStringLiteral("nodes");
    first.message = QStringLiteral("模型中没有节点。");
    first.suggestion = QStringLiteral("请先导入节点。");
    const TAS::AppError error = TAS::ErrorHandler::fromIssue(first);
    QCOMPARE(error.module, QStringLiteral("model"));
    QVERIFY(TAS::ErrorHandler::formatIssueLine(first).contains(QStringLiteral("[MODEL_NO_NODES]")));
    QVERIFY(TAS::ErrorHandler::formatIssueLine(first).contains(QStringLiteral("建议：请先导入节点")));
    QVERIFY(TAS::ErrorHandler::formatError(error).contains(QStringLiteral("[MODEL_NO_NODES]")));
    QVERIFY(TAS::ErrorHandler::formatError(error).contains(QStringLiteral("建议：请先导入节点")));

    TAS::ValidationIssue second = first;
    second.code = QStringLiteral("MODEL_NO_ELEMENTS");
    second.severity = TAS::IssueSeverity::Warning;
    const QString formatted = TAS::ErrorHandler::formatIssues({first, second}, 1);
    QVERIFY(formatted.contains(QStringLiteral("MODEL_NO_NODES")));
    QVERIFY(!formatted.contains(QStringLiteral("MODEL_NO_ELEMENTS")));
    QVERIFY(formatted.contains(QStringLiteral("其余 1 条问题已省略")));
    QVERIFY(TAS::ErrorHandler::formatIssues({}).isEmpty());
}

void TASQualityTests::loggerKeepsMemoryEntriesAndLevels()
{
    TAS::AppLogger logger;
    QString error;
    QVERIFY(logger.log(TAS::LogLevel::Info, QStringLiteral("quality"),
                       QStringLiteral("validate"), QStringLiteral("OK"),
                       QStringLiteral("校验通过"), QString(), &error));
    QVERIFY(logger.log(TAS::LogLevel::Error, QStringLiteral("solver"),
                       QStringLiteral("run"), QStringLiteral("FAIL"),
                       QStringLiteral("求解失败"), QStringLiteral("exit=7"), &error));
    QCOMPARE(logger.entries().size(), 2);
    QCOMPARE(TAS::AppLogger::levelKey(logger.entries()[0].level), QStringLiteral("info"));
    QCOMPARE(TAS::AppLogger::levelKey(logger.entries()[1].level), QStringLiteral("error"));
    QCOMPARE(logger.entries()[1].details, QStringLiteral("exit=7"));
    QVERIFY(!logger.entries()[0].timestampUtc.isNull());
    logger.clearEntries();
    QVERIFY(logger.entries().isEmpty());
}

void TASQualityTests::loggerAppendsJsonLinesToDailyFile()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    TAS::AppLogger logger(directory.filePath(QStringLiteral("logs")));
    QString error;
    QVERIFY2(logger.log(TAS::LogLevel::Warning, QStringLiteral("model"),
                        QStringLiteral("import"), QStringLiteral("WARN"),
                        QStringLiteral("第一条"), QStringLiteral("a=1"), &error),
             qPrintable(error));
    QVERIFY2(logger.log(TAS::LogLevel::Info, QStringLiteral("load"),
                        QStringLiteral("save"), QStringLiteral("OK"),
                        QStringLiteral("第二条"), QStringLiteral("b=2"), &error),
             qPrintable(error));

    const QDate date = logger.entries().first().timestampUtc.date();
    const QString path = logger.logFilePath(date);
    QVERIFY(QFile::exists(path));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    const QList<QByteArray> lines = file.readAll().split('\n');
    QStringList nonEmpty;
    for (const QByteArray& line : lines)
    {
        if (!line.trimmed().isEmpty())
            nonEmpty.append(QString::fromUtf8(line));
    }
    QCOMPARE(nonEmpty.size(), 2);
    const QJsonObject first = QJsonDocument::fromJson(nonEmpty[0].toUtf8()).object();
    const QJsonObject second = QJsonDocument::fromJson(nonEmpty[1].toUtf8()).object();
    QCOMPARE(first.value(QStringLiteral("level")).toString(), QStringLiteral("warning"));
    QCOMPARE(first.value(QStringLiteral("module")).toString(), QStringLiteral("model"));
    QCOMPARE(second.value(QStringLiteral("details")).toString(), QStringLiteral("b=2"));
    QVERIFY(!first.value(QStringLiteral("timestampUtc")).toString().isEmpty());
}

void TASQualityTests::solverRunLogCapturesStateAndTruncatesStreams()
{
    TAS::AppLogger logger;
    const QByteArray largeOutput(70000, 'x');
    QString error;
    QVERIFY2(logger.logSolverRun(QStringLiteral("OpenRadioss"),
                                 QStringLiteral("starter_win64.exe -i model.rad"),
                                 QStringLiteral("E:/work"), 7, true, false, 123,
                                 largeOutput, QByteArray("fatal"), &error),
             qPrintable(error));
    QCOMPARE(logger.entries().size(), 1);
    const TAS::LogEntry& entry = logger.entries().first();
    QCOMPARE(entry.level, TAS::LogLevel::Error);
    QCOMPARE(entry.code, QStringLiteral("SOLVER_RUN_FAILED"));
    QVERIFY(entry.message.contains(QStringLiteral("退出码 7")));
    const QJsonObject details = QJsonDocument::fromJson(entry.details.toUtf8()).object();
    QCOMPARE(details.value(QStringLiteral("solver")).toString(), QStringLiteral("OpenRadioss"));
    QCOMPARE(details.value(QStringLiteral("exitCode")).toInt(), 7);
    QCOMPARE(static_cast<qint64>(details.value(QStringLiteral("elapsedMs")).toDouble()), 123);
    QCOMPARE(details.value(QStringLiteral("stderr")).toString(), QStringLiteral("fatal"));
    QVERIFY(details.value(QStringLiteral("stdout")).toString().contains(QStringLiteral("[truncated 4464 bytes]")));
}

void TASQualityTests::loggerDiskFailureKeepsMemoryEntry()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString blockingFile = directory.filePath(QStringLiteral("not-a-directory"));
    QFile file(blockingFile);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("x");
    file.close();

    TAS::AppLogger logger(blockingFile);
    QString error;
    QVERIFY(!logger.log(TAS::LogLevel::Error, QStringLiteral("quality"),
                        QStringLiteral("log"), QStringLiteral("DISK"),
                        QStringLiteral("disk failure"), QString(), &error));
    QVERIFY(!error.isEmpty());
    QCOMPARE(logger.entries().size(), 1);
    QCOMPARE(logger.entries().first().code, QStringLiteral("DISK"));
}

QTEST_GUILESS_MAIN(TASQualityTests)

#include "TASQualityTests.moc"
