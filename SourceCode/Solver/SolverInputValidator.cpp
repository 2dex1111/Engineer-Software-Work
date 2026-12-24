#include "Solver/SolverInputValidator.h"

#include "Quality/ErrorHandler.h"
#include "Quality/InputValidator.h"

#include <QSet>

#include <cmath>
#include <limits>

namespace TAS
{
    namespace
    {
        bool validId(int id)
        {
            return id > 0 && id <= 999999999;
        }

        double elementLength(const Element& element, const QHash<int, Node>& nodes)
        {
            const auto it1 = nodes.constFind(element.node1);
            const auto it2 = nodes.constFind(element.node2);
            if (it1 == nodes.constEnd() || it2 == nodes.constEnd())
                return 0.0;
            return std::hypot(it2->x - it1->x, it2->y - it1->y);
        }

        void appendUnique(QStringList& list, const QString& message)
        {
            if (!list.contains(message))
                list.append(message);
        }
    }

    bool SolverInputValidator::isSupportedUnitSystem(const QString& unitSystem)
    {
        return unitSystem.trimmed().isEmpty() ||
               unitSystem.compare(QStringLiteral("m-N-Pa"), Qt::CaseInsensitive) == 0 ||
               unitSystem.compare(QStringLiteral("mm-N-MPa"), Qt::CaseInsensitive) == 0;
    }

    QHash<int, Load> SolverInputValidator::mergedLoads(const TASProject& project, QStringList* warnings)
    {
        QHash<int, Load> result;
        QSet<int> seen;
        for (const Load& load : project.loads)
        {
            const auto it = result.find(load.nodeId);
            if (it == result.end())
            {
                result.insert(load.nodeId, load);
            }
            else
            {
                it->fx += load.fx;
                it->fy += load.fy;
                if (it->fx != it->fx || it->fy != it->fy)
                {
                    if (warnings != nullptr)
                        warnings->append(QStringLiteral("节点 %1 合并荷载后出现非有限数值。").arg(load.nodeId));
                }
            }
            if (seen.contains(load.nodeId) && warnings != nullptr)
                warnings->append(QStringLiteral("节点 %1 存在多条荷载，已按分量求和合并。").arg(load.nodeId));
            seen.insert(load.nodeId);
        }
        return result;
    }

    QHash<int, BoundaryCondition> SolverInputValidator::mergedBoundaries(const TASProject& project,
                                                                         QStringList* warnings)
    {
        QHash<int, BoundaryCondition> result;
        QSet<int> seen;
        for (const BoundaryCondition& boundary : project.boundaryConditions)
        {
            auto it = result.find(boundary.nodeId);
            if (it == result.end())
            {
                result.insert(boundary.nodeId, boundary);
            }
            else
            {
                it->fixX = it->fixX || boundary.fixX;
                it->fixY = it->fixY || boundary.fixY;
            }
            if (seen.contains(boundary.nodeId) && warnings != nullptr)
                warnings->append(QStringLiteral("节点 %1 存在多条约束，已按 OR 合并。").arg(boundary.nodeId));
            seen.insert(boundary.nodeId);
        }
        return result;
    }

    QString SolverInputValidator::activeLoadCaseName(const TASProject& project)
    {
        const QString name = project.activeLoadCaseName.trimmed();
        return name.isEmpty() ? QStringLiteral("默认工况") : name;
    }

    SolverValidationResult SolverInputValidator::validateModel(const TASProject& project)
    {
        SolverValidationResult result;
        if (!isSupportedUnitSystem(project.unitSystem))
        {
            result.errors.append(QStringLiteral("不支持的单位体系：%1。当前仅支持 m-N-Pa 或 mm-N-MPa。")
                                     .arg(project.unitSystem));
        }
        if (project.nodes.isEmpty())
            result.errors.append(QStringLiteral("模型中没有节点，无法求解。"));
        if (project.elements.isEmpty())
            result.errors.append(QStringLiteral("模型中没有杆件，无法求解。"));

        QHash<int, Node> nodeMap;
        for (const Node& node : project.nodes)
        {
            if (!validId(node.id))
                result.errors.append(QStringLiteral("节点编号无效：%1（应为 1～999999999 的整数）。").arg(node.id));
            if (nodeMap.contains(node.id))
                result.errors.append(QStringLiteral("节点编号重复：%1。").arg(node.id));
            if (!std::isfinite(node.x) || !std::isfinite(node.y))
                result.errors.append(QStringLiteral("节点 %1 的坐标不是有限数值。").arg(node.id));
            nodeMap.insert(node.id, node);
        }

        QSet<int> elementIds;
        for (const Element& element : project.elements)
        {
            if (!validId(element.id))
                result.errors.append(QStringLiteral("杆件编号无效：%1（应为 1～999999999 的整数）。").arg(element.id));
            if (elementIds.contains(element.id))
                result.errors.append(QStringLiteral("杆件编号重复：%1。").arg(element.id));
            elementIds.insert(element.id);
            if (!std::isfinite(element.E) || element.E <= 0.0)
                result.errors.append(QStringLiteral("杆件 %1 的弹性模量 E 必须为正有限数。").arg(element.id));
            if (!std::isfinite(element.A) || element.A <= 0.0)
                result.errors.append(QStringLiteral("杆件 %1 的截面面积 A 必须为正有限数。").arg(element.id));
            if (element.nu && (!std::isfinite(*element.nu) || *element.nu <= -1.0 || *element.nu >= 0.5))
                result.errors.append(QStringLiteral("杆件 %1 的泊松比 ν 必须满足 -1 < ν < 0.5。").arg(element.id));
            if (element.node1 == element.node2)
                result.errors.append(QStringLiteral("杆件 %1 的两个节点相同。").arg(element.id));
            if (!nodeMap.contains(element.node1) || !nodeMap.contains(element.node2))
            {
                result.errors.append(QStringLiteral("杆件 %1 引用了不存在的节点（%2，%3）。")
                                         .arg(element.id).arg(element.node1).arg(element.node2));
                continue;
            }
            if (elementLength(element, nodeMap) <= 0.0)
                result.errors.append(QStringLiteral("杆件 %1 的几何长度为零。").arg(element.id));
        }

        QStringList warningList;
        const QHash<int, Load> loads = mergedLoads(project, &warningList);
        for (auto it = warningList.cbegin(); it != warningList.cend(); ++it)
            appendUnique(result.warnings, *it);
        for (auto it = loads.cbegin(); it != loads.cend(); ++it)
        {
            if (!nodeMap.contains(it.key()))
                result.errors.append(QStringLiteral("荷载引用了不存在的节点：%1。").arg(it.key()));
            if (!std::isfinite(it->fx) || !std::isfinite(it->fy))
                result.errors.append(QStringLiteral("节点 %1 的荷载不是有限数值。").arg(it.key()));
        }
        bool hasNonZeroLoad = false;
        for (const Load& load : loads)
        {
            if (load.fx != 0.0 || load.fy != 0.0)
                hasNonZeroLoad = true;
        }
        if (!loads.isEmpty() && !hasNonZeroLoad)
            result.errors.append(QStringLiteral("当前工况的全部节点荷载均为零，OpenRadioss 无法求解零荷载工况；请添加非零荷载或删除零荷载记录。"));
        if (loads.isEmpty() && !project.nodes.isEmpty())
            result.errors.append(QStringLiteral("当前工况没有节点荷载，OpenRadioss 无法求解空荷载工况；请在当前工况至少添加一个非零节点荷载。"));
        if (loads.isEmpty() && project.nodes.isEmpty())
            result.errors.append(QStringLiteral("当前模型没有节点和节点荷载，无法求解。"));

        warningList.clear();
        const QHash<int, BoundaryCondition> boundaries = mergedBoundaries(project, &warningList);
        for (auto it = warningList.cbegin(); it != warningList.cend(); ++it)
            appendUnique(result.warnings, *it);
        int fixedX = 0;
        int fixedY = 0;
        for (auto it = boundaries.cbegin(); it != boundaries.cend(); ++it)
        {
            if (!nodeMap.contains(it.key()))
                result.errors.append(QStringLiteral("约束引用了不存在的节点：%1。").arg(it.key()));
            if (it->fixX)
                ++fixedX;
            if (it->fixY)
                ++fixedY;
        }
        if (!boundaries.isEmpty() || !project.nodes.isEmpty())
        {
            if (fixedX == 0 || fixedY == 0 || fixedX + fixedY < 3)
            {
                result.errors.append(
                    QStringLiteral("支座约束不足：二维桁架至少需要 3 个独立的平动约束（当前约束 X=%1、Y=%2）。")
                        .arg(fixedX).arg(fixedY));
            }
        }

        return result;
    }

    SolverValidationResult SolverInputValidator::validateSettings(const TASProject& project)
    {
        SolverValidationResult result;
        const SolverSettings& settings = project.solver;
        const QString solverName = settings.solverName.trimmed();
        if (!solverName.isEmpty() &&
            !solverName.contains(QStringLiteral("openradioss"), Qt::CaseInsensitive) &&
            !solverName.contains(QStringLiteral("opencourant"), Qt::CaseInsensitive))
        {
            result.errors.append(QStringLiteral("当前求解适配层仅支持 OpenRadioss（或其兼容分支 OpenCourant），"
                                                "当前配置为：%1。").arg(solverName));
        }

        const QString method = settings.analysisMethod.trimmed();
        if (!method.isEmpty() &&
            method.compare(QStringLiteral("dynamic-relaxation"), Qt::CaseInsensitive) != 0 &&
            method.compare(QStringLiteral("implicit-linear"), Qt::CaseInsensitive) != 0)
        {
            result.errors.append(QStringLiteral("不支持的分析方式：%1。").arg(method));
        }
        if (settings.threads < 1)
            result.errors.append(QStringLiteral("线程数必须不小于 1。"));
        if (settings.timeoutSeconds < 1)
            result.errors.append(QStringLiteral("超时时间必须不小于 1 秒。"));
        if (!std::isfinite(settings.density) || settings.density < 0.0)
            result.errors.append(QStringLiteral("材料密度必须为非负有限数。"));
        if (!std::isfinite(settings.relaxationPeriod) || settings.relaxationPeriod < 0.0)
            result.errors.append(QStringLiteral("动力松弛周期必须为非负有限数。"));
        if (!std::isfinite(settings.relaxationTime) || settings.relaxationTime < 0.0)
            result.errors.append(QStringLiteral("动力松弛总时长必须为非负有限数。"));
        if (settings.inputFileName.trimmed().isEmpty())
            result.errors.append(QStringLiteral("求解输入文件名不能为空。"));
        if (settings.outputFileName.trimmed().isEmpty())
            result.errors.append(QStringLiteral("结果输出文件名不能为空。"));
        return result;
    }

    SolverValidationResult SolverInputValidator::validateAll(const TASProject& project)
    {
        // 求解层最终入口复用成员7统一校验器；validateModel/validateSettings
        // 仍保留给输入卡生成和兼容测试。启动器与工作目录允许由 SolverService
        // 自动探测，因此这里打开对应选项。
        ValidationOptions options;
        options.allowExecutableAutoDetection = true;
        options.allowDefaultWorkingDirectory = true;
        const QVector<ValidationIssue> issues = InputValidator::validate(project, options);

        SolverValidationResult result;
        for (const ValidationIssue& issue : issues)
        {
            const QString line = ErrorHandler::formatIssueLine(issue);
            if (issue.severity == IssueSeverity::Error)
                appendUnique(result.errors, line);
            else
                appendUnique(result.warnings, line);
        }

        // 保留求解层对“多条荷载/约束按节点合并”和“零荷载”的兼容警告。
        const SolverValidationResult legacy = validateModel(project);
        for (const QString& warning : legacy.warnings)
            appendUnique(result.warnings, warning);
        return result;
    }
}
