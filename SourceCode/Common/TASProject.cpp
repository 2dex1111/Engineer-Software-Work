#include "Common/TASProject.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QSaveFile>
#include <QFile>
#include <QFileInfo>
#include <QSet>

#include <cmath>
#include <limits>

namespace TAS
{
    namespace
    {
        bool setError(QString* error, const QString& message)
        {
            if (error != nullptr)
                *error = message;
            return false;
        }

        bool readDouble(const QJsonValue& value, const QString& context, double& out, QString* error)
        {
            if (!value.isDouble())
                return setError(error, QStringLiteral("%1 必须为数值。").arg(context));
            out = value.toDouble();
            if (!std::isfinite(out))
                return setError(error, QStringLiteral("%1 不是有效有限数值。").arg(context));
            return true;
        }

        bool readInt(const QJsonValue& value, const QString& context, int& out, QString* error)
        {
            if (!value.isDouble())
                return setError(error, QStringLiteral("%1 必须为整数。").arg(context));
            const double number = value.toDouble();
            if (!std::isfinite(number) || std::floor(number) != number ||
                number < static_cast<double>(std::numeric_limits<int>::min()) ||
                number > static_cast<double>(std::numeric_limits<int>::max()))
            {
                return setError(error, QStringLiteral("%1 不是有效整数。").arg(context));
            }
            out = static_cast<int>(number);
            return true;
        }

        bool readString(const QJsonValue& value, const QString& context, QString& out, QString* error)
        {
            if (!value.isString())
                return setError(error, QStringLiteral("%1 必须为字符串。").arg(context));
            out = value.toString();
            return true;
        }

        bool readOptionalString(const QJsonObject& object, const char* key, QString& out, QString* error)
        {
            const QString keyName = QString::fromLatin1(key);
            if (!object.contains(keyName))
                return true;
            return readString(object.value(keyName), keyName, out, error);
        }

        bool readOptionalInt(const QJsonObject& object, const char* key, int& out, QString* error)
        {
            const QString keyName = QString::fromLatin1(key);
            if (!object.contains(keyName))
                return true;
            return readInt(object.value(keyName), keyName, out, error);
        }

        bool readOptionalDouble(const QJsonObject& object, const char* key, double& out, QString* error)
        {
            const QString keyName = QString::fromLatin1(key);
            if (!object.contains(keyName))
                return true;
            return readDouble(object.value(keyName), keyName, out, error);
        }

        template <typename T, typename ParseFunction>
        bool readObjectArray(const QJsonObject& root, const char* key, QVector<T>& out, ParseFunction parse,
                             QString* error)
        {
            const QString keyName = QString::fromLatin1(key);
            if (!root.contains(keyName))
                return true;

            const QJsonValue value = root.value(keyName);
            if (!value.isArray())
                return setError(error, QStringLiteral("%1 必须为数组。").arg(keyName));

            const QJsonArray array = value.toArray();
            out.clear();
            out.reserve(array.size());
            for (int index = 0; index < array.size(); ++index)
            {
                if (!array.at(index).isObject())
                    return setError(error, QStringLiteral("%1[%2] 必须为对象。").arg(keyName).arg(index));
                T item;
                if (!parse(array.at(index).toObject(), QStringLiteral("%1[%2].").arg(keyName).arg(index), item, error))
                    return false;
                out.append(item);
            }
            return true;
        }
    }

    QJsonObject TASProject::toJson() const
    {
        QJsonObject root;
        root.insert(QStringLiteral("format"), QString::fromLatin1(FormatName));
        // 单一默认工况继续写入 v1，旧版团队程序仍可读取。
        // 存在命名或多工况时使用 v2，避免旧版程序静默丢失数据。
        const bool extendedCases = !inactiveLoadCases.isEmpty() ||
                                   activeLoadCaseName != QStringLiteral("默认工况");
        root.insert(QStringLiteral("version"), extendedCases ? FormatVersion : 1);
        root.insert(QStringLiteral("name"), name);
        root.insert(QStringLiteral("description"), description);
        root.insert(QStringLiteral("unitSystem"), unitSystem);

        QJsonObject solverJson;
        solverJson.insert(QStringLiteral("name"), solver.solverName);
        solverJson.insert(QStringLiteral("executablePath"), solver.executablePath);
        solverJson.insert(QStringLiteral("enginePath"), solver.enginePath);
        solverJson.insert(QStringLiteral("workingDirectory"), solver.workingDirectory);
        solverJson.insert(QStringLiteral("inputFileName"), solver.inputFileName);
        solverJson.insert(QStringLiteral("outputFileName"), solver.outputFileName);
        solverJson.insert(QStringLiteral("analysisMethod"), solver.analysisMethod);
        solverJson.insert(QStringLiteral("density"), solver.density);
        solverJson.insert(QStringLiteral("relaxationPeriod"), solver.relaxationPeriod);
        solverJson.insert(QStringLiteral("relaxationTime"), solver.relaxationTime);
        solverJson.insert(QStringLiteral("threads"), solver.threads);
        solverJson.insert(QStringLiteral("timeoutSeconds"), solver.timeoutSeconds);
        root.insert(QStringLiteral("solver"), solverJson);

        QJsonArray nodeArray;
        for (const Node& node : nodes)
        {
            QJsonObject object;
            object.insert(QStringLiteral("id"), node.id);
            object.insert(QStringLiteral("x"), node.x);
            object.insert(QStringLiteral("y"), node.y);
            nodeArray.append(object);
        }
        root.insert(QStringLiteral("nodes"), nodeArray);

        QJsonArray elementArray;
        for (const Element& element : elements)
        {
            QJsonObject object;
            object.insert(QStringLiteral("id"), element.id);
            object.insert(QStringLiteral("node1"), element.node1);
            object.insert(QStringLiteral("node2"), element.node2);
            object.insert(QStringLiteral("E"), element.E);
            object.insert(QStringLiteral("A"), element.A);
            if (element.nu)
                object.insert(QStringLiteral("nu"), *element.nu);
            elementArray.append(object);
        }
        root.insert(QStringLiteral("elements"), elementArray);

        const auto encodeLoads = [](const QVector<Load>& values) {
            QJsonArray array;
            for (const Load& load : values)
                array.append(QJsonObject{{QStringLiteral("nodeId"), load.nodeId},
                                         {QStringLiteral("fx"), load.fx},
                                         {QStringLiteral("fy"), load.fy}});
            return array;
        };
        root.insert(QStringLiteral("loads"), encodeLoads(loads));
        if (extendedCases)
        {
            root.insert(QStringLiteral("activeLoadCaseName"), activeLoadCaseName);
            QJsonArray cases;
            for (const LoadCase& item : inactiveLoadCases)
                cases.append(QJsonObject{{QStringLiteral("name"), item.name},
                                         {QStringLiteral("loads"), encodeLoads(item.loads)}});
            root.insert(QStringLiteral("inactiveLoadCases"), cases);
        }

        QJsonArray boundaryArray;
        for (const BoundaryCondition& bc : boundaryConditions)
        {
            QJsonObject object;
            object.insert(QStringLiteral("nodeId"), bc.nodeId);
            object.insert(QStringLiteral("fixX"), bc.fixX);
            object.insert(QStringLiteral("fixY"), bc.fixY);
            boundaryArray.append(object);
        }
        root.insert(QStringLiteral("boundaryConditions"), boundaryArray);

        QJsonObject resultsJson;
        QJsonArray nodeResultArray;
        for (const NodeResult& result : nodeResults)
        {
            QJsonObject object;
            object.insert(QStringLiteral("nodeId"), result.nodeId);
            object.insert(QStringLiteral("ux"), result.ux);
            object.insert(QStringLiteral("uy"), result.uy);
            nodeResultArray.append(object);
        }
        resultsJson.insert(QStringLiteral("nodeResults"), nodeResultArray);

        QJsonArray elementResultArray;
        for (const ElementResult& result : elementResults)
        {
            QJsonObject object;
            object.insert(QStringLiteral("elementId"), result.elementId);
            object.insert(QStringLiteral("axialForce"), result.axialForce);
            elementResultArray.append(object);
        }
        resultsJson.insert(QStringLiteral("elementResults"), elementResultArray);
        root.insert(QStringLiteral("results"), resultsJson);

        return root;
    }

    bool TASProject::fromJson(const QJsonObject& root, TASProject& project, QString* error)
    {
        if (root.value(QStringLiteral("format")).toString() != QLatin1String(FormatName))
            return setError(error, QStringLiteral("不是有效的 TAS 工程文件：format 字段缺失或不匹配。"));

        if (!root.contains(QStringLiteral("version")) || !root.value(QStringLiteral("version")).isDouble())
            return setError(error, QStringLiteral("工程文件缺少有效的 version 字段。"));

        const double versionNumber = root.value(QStringLiteral("version")).toDouble();
        if (!std::isfinite(versionNumber) || std::floor(versionNumber) != versionNumber)
            return setError(error, QStringLiteral("工程文件的 version 字段不是有效整数。"));
        if (versionNumber < 1)
            return setError(error, QStringLiteral("工程文件版本号无效：%1。").arg(versionNumber));
        if (versionNumber > FormatVersion)
            return setError(error, QStringLiteral("工程文件版本 %1 高于当前支持的版本 %2。")
                                       .arg(static_cast<int>(versionNumber))
                                       .arg(FormatVersion));

        TASProject loaded;

        if (!root.value(QStringLiteral("name")).isString())
            return setError(error, QStringLiteral("工程文件缺少字符串类型的 name 字段。"));
        loaded.name = root.value(QStringLiteral("name")).toString();

        if (root.contains(QStringLiteral("description")))
        {
            if (!readString(root.value(QStringLiteral("description")), QStringLiteral("description"),
                            loaded.description, error))
                return false;
        }

        if (root.contains(QStringLiteral("unitSystem")))
        {
            if (!readString(root.value(QStringLiteral("unitSystem")), QStringLiteral("unitSystem"),
                            loaded.unitSystem, error))
                return false;
        }

        if (root.contains(QStringLiteral("solver")))
        {
            if (!root.value(QStringLiteral("solver")).isObject())
                return setError(error, QStringLiteral("solver 字段必须为对象。"));
            const QJsonObject solverObject = root.value(QStringLiteral("solver")).toObject();
            if (!readOptionalString(solverObject, "name", loaded.solver.solverName, error)) return false;
            if (!readOptionalString(solverObject, "executablePath", loaded.solver.executablePath, error)) return false;
            if (!readOptionalString(solverObject, "enginePath", loaded.solver.enginePath, error)) return false;
            if (!readOptionalString(solverObject, "workingDirectory", loaded.solver.workingDirectory, error)) return false;
            if (!readOptionalString(solverObject, "inputFileName", loaded.solver.inputFileName, error)) return false;
            if (!readOptionalString(solverObject, "outputFileName", loaded.solver.outputFileName, error)) return false;
            if (!readOptionalString(solverObject, "analysisMethod", loaded.solver.analysisMethod, error)) return false;
            if (!readOptionalDouble(solverObject, "density", loaded.solver.density, error)) return false;
            if (!readOptionalDouble(solverObject, "relaxationPeriod", loaded.solver.relaxationPeriod, error)) return false;
            if (!readOptionalDouble(solverObject, "relaxationTime", loaded.solver.relaxationTime, error)) return false;
            if (!readOptionalInt(solverObject, "threads", loaded.solver.threads, error)) return false;
            if (!readOptionalInt(solverObject, "timeoutSeconds", loaded.solver.timeoutSeconds, error)) return false;
        }

        const auto parseNode = [](const QJsonObject& object, const QString& prefix, Node& node, QString* err) {
            return readInt(object.value(QStringLiteral("id")), prefix + QStringLiteral("id"), node.id, err) &&
                   readDouble(object.value(QStringLiteral("x")), prefix + QStringLiteral("x"), node.x, err) &&
                   readDouble(object.value(QStringLiteral("y")), prefix + QStringLiteral("y"), node.y, err);
        };
        if (!readObjectArray(root, "nodes", loaded.nodes, parseNode, error))
            return false;

        const auto parseElement = [](const QJsonObject& object, const QString& prefix, Element& element, QString* err) {
            const bool base = readInt(object.value(QStringLiteral("id")), prefix + QStringLiteral("id"), element.id, err) &&
                              readInt(object.value(QStringLiteral("node1")), prefix + QStringLiteral("node1"), element.node1, err) &&
                              readInt(object.value(QStringLiteral("node2")), prefix + QStringLiteral("node2"), element.node2, err) &&
                              readDouble(object.value(QStringLiteral("E")), prefix + QStringLiteral("E"), element.E, err) &&
                              readDouble(object.value(QStringLiteral("A")), prefix + QStringLiteral("A"), element.A, err);
            if (!base)
                return false;
            element.nu.reset();
            const QString nuKey = QStringLiteral("nu");
            if (!object.contains(nuKey))
                return true;
            double nu = 0.0;
            if (!readDouble(object.value(nuKey), prefix + nuKey, nu, err))
                return false;
            element.nu = nu;
            return true;
        };
        if (!readObjectArray(root, "elements", loaded.elements, parseElement, error))
            return false;

        const auto parseLoad = [](const QJsonObject& object, const QString& prefix, Load& load, QString* err) {
            return readInt(object.value(QStringLiteral("nodeId")), prefix + QStringLiteral("nodeId"), load.nodeId, err) &&
                   readDouble(object.value(QStringLiteral("fx")), prefix + QStringLiteral("fx"), load.fx, err) &&
                   readDouble(object.value(QStringLiteral("fy")), prefix + QStringLiteral("fy"), load.fy, err);
        };
        if (!readObjectArray(root, "loads", loaded.loads, parseLoad, error))
            return false;

        // v1 仅有顶层 loads，自动迁移为默认工况；v2 显式存储工况元数据。
        if (versionNumber >= 2)
        {
            if (!readString(root.value(QStringLiteral("activeLoadCaseName")),
                            QStringLiteral("activeLoadCaseName"), loaded.activeLoadCaseName, error))
                return false;
            if (loaded.activeLoadCaseName.trimmed().isEmpty() ||
                loaded.activeLoadCaseName != loaded.activeLoadCaseName.trimmed())
                return setError(error, QStringLiteral("当前工况名称无效。"));
            if (!root.value(QStringLiteral("inactiveLoadCases")).isArray())
                return setError(error, QStringLiteral("inactiveLoadCases 必须为数组。"));
            QSet<QString> caseNames{loaded.activeLoadCaseName.toCaseFolded()};
            const auto parseCase = [&parseLoad, &caseNames](const QJsonObject& object, const QString& prefix,
                                                           LoadCase& item, QString* err) {
                if (!readString(object.value(QStringLiteral("name")), prefix + QStringLiteral("name"),
                                item.name, err)) return false;
                if (item.name.trimmed().isEmpty() || item.name != item.name.trimmed() ||
                    caseNames.contains(item.name.toCaseFolded()))
                    return setError(err, prefix + QStringLiteral("工况名称为空、含首尾空白或重复。"));
                if (!object.value(QStringLiteral("loads")).isArray())
                    return setError(err, prefix + QStringLiteral("loads 必须为数组。"));
                caseNames.insert(item.name.toCaseFolded());
                return readObjectArray(object, "loads", item.loads, parseLoad, err);
            };
            if (!readObjectArray(root, "inactiveLoadCases", loaded.inactiveLoadCases, parseCase, error))
                return false;
        }

        const auto parseBoundary = [](const QJsonObject& object, const QString& prefix, BoundaryCondition& bc,
                                      QString* err) {
            if (!readInt(object.value(QStringLiteral("nodeId")), prefix + QStringLiteral("nodeId"), bc.nodeId, err))
                return false;
            if (!object.value(QStringLiteral("fixX")).isBool() || !object.value(QStringLiteral("fixY")).isBool())
                return setError(err, QStringLiteral("%1fixX/fixY 必须为布尔值。").arg(prefix));
            bc.fixX = object.value(QStringLiteral("fixX")).toBool();
            bc.fixY = object.value(QStringLiteral("fixY")).toBool();
            return true;
        };
        if (!readObjectArray(root, "boundaryConditions", loaded.boundaryConditions, parseBoundary, error))
            return false;

        if (root.contains(QStringLiteral("results")))
        {
            if (!root.value(QStringLiteral("results")).isObject())
                return setError(error, QStringLiteral("results 字段必须为对象。"));
            const QJsonObject resultsObject = root.value(QStringLiteral("results")).toObject();

            const auto parseNodeResult = [](const QJsonObject& object, const QString& prefix,
                                            NodeResult& result, QString* err) {
                return readInt(object.value(QStringLiteral("nodeId")), prefix + QStringLiteral("nodeId"),
                               result.nodeId, err) &&
                       readDouble(object.value(QStringLiteral("ux")), prefix + QStringLiteral("ux"), result.ux, err) &&
                       readDouble(object.value(QStringLiteral("uy")), prefix + QStringLiteral("uy"), result.uy, err);
            };
            if (!readObjectArray(resultsObject, "nodeResults", loaded.nodeResults, parseNodeResult, error))
                return false;

            const auto parseElementResult = [](const QJsonObject& object, const QString& prefix,
                                               ElementResult& result, QString* err) {
                return readInt(object.value(QStringLiteral("elementId")), prefix + QStringLiteral("elementId"),
                               result.elementId, err) &&
                       readDouble(object.value(QStringLiteral("axialForce")), prefix + QStringLiteral("axialForce"),
                                  result.axialForce, err);
            };
            if (!readObjectArray(resultsObject, "elementResults", loaded.elementResults, parseElementResult, error))
                return false;
        }

        project = loaded;
        return true;
    }

    bool TASProject::save(const QString& filePath, QString* error) const
    {
        if (filePath.trimmed().isEmpty())
            return setError(error, QStringLiteral("工程文件路径为空。"));

        QSaveFile file(filePath);
        if (!file.open(QIODevice::WriteOnly))
            return setError(error, QStringLiteral("无法写入工程文件：%1").arg(file.errorString()));

        const QByteArray data = QJsonDocument(toJson()).toJson(QJsonDocument::Indented);
        if (file.write(data) != data.size())
        {
            file.cancelWriting();
            return setError(error, QStringLiteral("写入工程文件失败：%1").arg(file.errorString()));
        }
        if (!file.commit())
            return setError(error, QStringLiteral("提交工程文件失败：%1").arg(file.errorString()));

        return true;
    }

    bool TASProject::load(const QString& filePath, TASProject& project, QString* error)
    {
        if (filePath.trimmed().isEmpty())
            return setError(error, QStringLiteral("工程文件路径为空。"));

        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly))
            return setError(error, QStringLiteral("无法读取工程文件：%1").arg(file.errorString()));

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
        if (parseError.error != QJsonParseError::NoError)
        {
            return setError(error, QStringLiteral("工程文件 JSON 解析失败（位置 %1）：%2")
                                       .arg(parseError.offset)
                                       .arg(parseError.errorString()));
        }
        if (!document.isObject())
            return setError(error, QStringLiteral("工程文件根节点必须为 JSON 对象。"));

        return fromJson(document.object(), project, error);
    }
}
