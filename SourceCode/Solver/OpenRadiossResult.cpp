#include "Solver/OpenRadiossResult.h"

#include <QDir>
#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <QSet>

#include <cmath>
#include <limits>

namespace TAS
{
    namespace
    {
        bool fail(QString* error, const QString& message)
        {
            if (error != nullptr)
                *error = message;
            return false;
        }

        QString escapeRegex(const QString& text)
        {
            QString escaped;
            escaped.reserve(text.size() * 2);
            for (const QChar character : text)
            {
                if (character.isLetterOrNumber() || character == QLatin1Char('_'))
                {
                    escaped.append(character);
                }
                else
                {
                    escaped.append(QLatin1Char('\\'));
                    escaped.append(character);
                }
            }
            return escaped;
        }

        bool parseNodeLine(const QString& line, NodeResult& result, QString* error)
        {
            if (line.size() < 50)
                return fail(error, QStringLiteral("位移结果行长度不足，疑似格式损坏：%1").arg(line.trimmed()));
            bool okId = false;
            bool okX = false;
            bool okY = false;
            const int id = line.mid(0, 10).trimmed().toInt(&okId);
            const double ux = line.mid(10, 20).trimmed().toDouble(&okX);
            const double uy = line.mid(30, 20).trimmed().toDouble(&okY);
            if (!okId || id <= 0 || !okX || !okY ||
                !std::isfinite(ux) || !std::isfinite(uy))
            {
                return fail(error, QStringLiteral("位移结果行解析失败：%1").arg(line.trimmed()));
            }
            result.nodeId = id;
            result.ux = ux;
            result.uy = uy;
            return true;
        }
    }

    bool OpenRadiossResult::parseStyText(const QString& text, QVector<NodeResult>& results,
                                         double* time, QString* error)
    {
        const QStringList lines = text.split(QLatin1Char('\n'));
        double parsedTime = 0.0;
        bool hasTime = false;

        for (int index = 0; index < lines.size(); ++index)
        {
            const QString trimmed = lines.at(index).trimmed();
            if (trimmed == QStringLiteral("/GLOBAL"))
            {
                for (int j = index + 1; j < lines.size(); ++j)
                {
                    const QString candidate = lines.at(j).trimmed();
                    if (candidate.isEmpty() || candidate.startsWith(QLatin1Char('#')))
                        continue;
                    if (candidate.startsWith(QLatin1Char('/')))
                        break;
                    const QStringList fields = candidate.split(QRegularExpression(QStringLiteral("\\s+")),
                                                               Qt::SkipEmptyParts);
                    if (!fields.isEmpty())
                    {
                        bool ok = false;
                        const double value = fields.first().toDouble(&ok);
                        if (ok && std::isfinite(value))
                        {
                            parsedTime = value;
                            hasTime = true;
                        }
                    }
                    break;
                }
            }
        }

        results.clear();
        QSet<int> seenNodes;
        bool foundDisplacement = false;
        for (int index = 0; index < lines.size(); ++index)
        {
            const QString header = lines.at(index).trimmed();
            if (!header.startsWith(QStringLiteral("/NODAL")))
                continue;
            if (!header.contains(QStringLiteral("/VECTOR")) ||
                !header.contains(QStringLiteral("/DISPLACE")) ||
                header.contains(QStringLiteral("/COORDINATE")))
            {
                continue;
            }

            foundDisplacement = true;
            for (int j = index + 1; j < lines.size(); ++j)
            {
                QString line = lines.at(j);
                if (line.endsWith(QLatin1Char('\r')))
                    line.chop(1);
                const QString trimmed = line.trimmed();
                if (trimmed.isEmpty() || trimmed.startsWith(QLatin1Char('#')))
                    continue;
                if (trimmed.startsWith(QLatin1Char('/')))
                    break;
                if (!trimmed.at(0).isDigit() && trimmed.at(0) != QLatin1Char('-'))
                    continue;

                NodeResult result;
                if (!parseNodeLine(line, result, error))
                    return false;
                if (seenNodes.contains(result.nodeId))
                    return fail(error, QStringLiteral("位移结果中节点编号重复：%1。").arg(result.nodeId));
                seenNodes.insert(result.nodeId);
                results.append(result);
            }
        }

        if (!foundDisplacement)
            return fail(error, QStringLiteral("求解器输出中未找到节点位移段（/NODAL /VECTOR /DISPLACEMENT）。"));
        if (results.isEmpty())
            return fail(error, QStringLiteral("求解器输出中的节点位移段为空。"));
        if (time != nullptr)
            *time = hasTime ? parsedTime : 0.0;
        return true;
    }

    bool OpenRadiossResult::readStyFile(const QString& filePath, QVector<NodeResult>& results,
                                        double* time, QString* error)
    {
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly))
            return fail(error, QStringLiteral("无法打开位移结果文件：%1。").arg(filePath));
        const QString text = QString::fromLatin1(file.readAll());
        if (text.trimmed().isEmpty())
            return fail(error, QStringLiteral("位移结果文件为空：%1。").arg(filePath));
        return parseStyText(text, results, time, error);
    }

    bool OpenRadiossResult::findLatestSty(const QString& directory, const QString& runRoot,
                                          QString* filePath, QVector<NodeResult>& results,
                                          double* time, QString* error)
    {
        QDir dir(directory);
        if (!dir.exists())
            return fail(error, QStringLiteral("求解工作目录不存在：%1。").arg(directory));
        const QRegularExpression expression(
            QStringLiteral("^%1_\\d{4}\\.sty$").arg(escapeRegex(runRoot)));
        const QStringList candidates = dir.entryList(QStringList() << (runRoot + QStringLiteral("_*.sty")),
                                                     QDir::Files, QDir::Name);
        if (candidates.isEmpty())
            return fail(error, QStringLiteral("求解器未生成 .sty 位移输出文件。"));

        QString bestPath;
        double bestTime = -std::numeric_limits<double>::infinity();
        QVector<NodeResult> bestResults;
        QString lastError;
        for (const QString& name : candidates)
        {
            if (!expression.match(name).hasMatch())
                continue;
            QVector<NodeResult> current;
            double currentTime = 0.0;
            const QString fullPath = dir.filePath(name);
            QString parseError;
            if (!readStyFile(fullPath, current, &currentTime, &parseError))
            {
                lastError = parseError;
                continue;
            }
            if (bestPath.isEmpty() || currentTime >= bestTime)
            {
                bestPath = fullPath;
                bestTime = currentTime;
                bestResults = current;
            }
        }

        if (bestPath.isEmpty())
        {
            return fail(error, lastError.isEmpty()
                                   ? QStringLiteral("未找到可解析的 .sty 位移输出文件。")
                                   : lastError);
        }
        if (filePath != nullptr)
            *filePath = bestPath;
        if (time != nullptr)
            *time = bestTime;
        results = bestResults;
        return true;
    }

    bool OpenRadiossResult::computeElementForces(const TASProject& project,
                                                 const QVector<NodeResult>& nodeResults,
                                                 QVector<ElementResult>& elementResults,
                                                 QString* error)
    {
        QHash<int, NodeResult> resultMap;
        for (const NodeResult& result : nodeResults)
        {
            if (resultMap.contains(result.nodeId))
                return fail(error, QStringLiteral("节点位移结果存在重复编号：%1。").arg(result.nodeId));
            resultMap.insert(result.nodeId, result);
        }
        QHash<int, Node> nodeMap;
        for (const Node& node : project.nodes)
            nodeMap.insert(node.id, node);

        for (const Node& node : project.nodes)
        {
            if (!resultMap.contains(node.id))
                return fail(error, QStringLiteral("求解结果缺少节点 %1 的位移。").arg(node.id));
        }

        elementResults.clear();
        elementResults.reserve(project.elements.size());
        for (const Element& element : project.elements)
        {
            const auto it1 = nodeMap.constFind(element.node1);
            const auto it2 = nodeMap.constFind(element.node2);
            if (it1 == nodeMap.constEnd() || it2 == nodeMap.constEnd())
                return fail(error, QStringLiteral("杆件 %1 引用了不存在的节点。").arg(element.id));
            const double dx = it2->x - it1->x;
            const double dy = it2->y - it1->y;
            const double length = std::hypot(dx, dy);
            if (length <= 0.0 || !std::isfinite(length))
                return fail(error, QStringLiteral("杆件 %1 的几何长度无效。").arg(element.id));
            if (!std::isfinite(element.E) || !std::isfinite(element.A) ||
                element.E <= 0.0 || element.A <= 0.0)
            {
                return fail(error, QStringLiteral("杆件 %1 的 E/A 参数无效。").arg(element.id));
            }

            const NodeResult first = resultMap.value(element.node1);
            const NodeResult second = resultMap.value(element.node2);
            const double deltaLength =
                (second.ux - first.ux) * (dx / length) + (second.uy - first.uy) * (dy / length);
            const double force = element.E * element.A / length * deltaLength;
            if (!std::isfinite(force))
                return fail(error, QStringLiteral("杆件 %1 的轴力计算结果不是有限数值。").arg(element.id));
            elementResults.append(ElementResult{element.id, force});
        }
        return true;
    }

    bool OpenRadiossResult::buildResults(const TASProject& project,
                                         const QVector<NodeResult>& nodeResults,
                                         QVector<ElementResult>& elementResults,
                                         QString* error)
    {
        return computeElementForces(project, nodeResults, elementResults, error);
    }
}
