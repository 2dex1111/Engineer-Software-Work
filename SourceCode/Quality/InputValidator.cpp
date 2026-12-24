#include "Quality/InputValidator.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QSet>

#include <algorithm>
#include <cmath>

namespace
{
    bool isFinite(double value)
    {
        return std::isfinite(value);
    }

    bool isPlainFileName(const QString& name)
    {
        return !name.trimmed().isEmpty() &&
               name != QStringLiteral(".") &&
               name != QStringLiteral("..") &&
               !name.contains(QLatin1Char('/')) &&
               !name.contains(QLatin1Char('\\')) &&
               QFileInfo(name).fileName() == name;
    }

    int numericRank(QVector<double> matrix, int size, double relativeTolerance)
    {
        if (size <= 0)
            return 0;

        double maxAbs = 0.0;
        for (const double value : matrix)
            maxAbs = std::max(maxAbs, std::fabs(value));
        if (!(maxAbs > 0.0) || !isFinite(maxAbs))
            return 0;

        const double tolerance = maxAbs * std::max(1, size) *
                                 std::max(relativeTolerance, 1.0e-14);
        int rank = 0;
        for (int column = 0; column < size && rank < size; ++column)
        {
            int pivotRow = rank;
            double pivotAbs = 0.0;
            for (int row = rank; row < size; ++row)
            {
                const double value = std::fabs(matrix[row * size + column]);
                if (value > pivotAbs)
                {
                    pivotAbs = value;
                    pivotRow = row;
                }
            }
            if (pivotAbs <= tolerance)
                continue;

            if (pivotRow != rank)
            {
                for (int col = 0; col < size; ++col)
                    std::swap(matrix[rank * size + col], matrix[pivotRow * size + col]);
            }

            const double pivot = matrix[rank * size + column];
            for (int row = rank + 1; row < size; ++row)
            {
                const double below = matrix[row * size + column];
                if (std::fabs(below) <= tolerance)
                    continue;
                const double factor = below / pivot;
                for (int col = column; col < size; ++col)
                    matrix[row * size + col] -= factor * matrix[rank * size + col];
            }
            ++rank;
        }
        return rank;
    }
}

namespace TAS
{
    QVector<ValidationIssue> InputValidator::validate(const TASProject& project,
                                                       const ValidationOptions& options)
    {
        QVector<ValidationIssue> issues;
        const auto add = [&issues](const QString& code,
                                   IssueCategory category,
                                   const QString& objectType,
                                   int objectId,
                                   const QString& field,
                                   const QString& message,
                                   const QString& suggestion,
                                   IssueSeverity severity = IssueSeverity::Error) {
            ValidationIssue issue;
            issue.code = code;
            issue.severity = severity;
            issue.category = category;
            issue.objectType = objectType;
            issue.objectId = objectId;
            issue.field = field;
            issue.message = message;
            issue.suggestion = suggestion;
            issues.append(issue);
        };

        if (project.unitSystem != QStringLiteral("m-N-Pa") &&
            project.unitSystem != QStringLiteral("mm-N-MPa"))
        {
            add(QStringLiteral("PROJECT_UNSUPPORTED_UNIT"),
                IssueCategory::Project, QStringLiteral("project"), 0, QStringLiteral("unitSystem"),
                QStringLiteral("不支持的单位体系：%1").arg(project.unitSystem),
                QStringLiteral("请选择 m-N-Pa 或 mm-N-MPa。"));
        }

        bool modelDataValid = true;
        if (project.nodes.isEmpty())
        {
            modelDataValid = false;
            add(QStringLiteral("MODEL_NO_NODES"), IssueCategory::Model,
                QStringLiteral("project"), 0, QStringLiteral("nodes"),
                QStringLiteral("模型中没有节点。"),
                QStringLiteral("请先导入或建立至少一个节点。"));
        }
        if (project.elements.isEmpty())
        {
            modelDataValid = false;
            add(QStringLiteral("MODEL_NO_ELEMENTS"), IssueCategory::Model,
                QStringLiteral("project"), 0, QStringLiteral("elements"),
                QStringLiteral("模型中没有杆件。"),
                QStringLiteral("请连接至少一根有效杆件。"));
        }

        QHash<int, Node> nodesById;
        for (const Node& node : project.nodes)
        {
            if (node.id <= 0)
            {
                modelDataValid = false;
                add(QStringLiteral("NODE_INVALID_ID"), IssueCategory::Model,
                    QStringLiteral("node"), node.id, QStringLiteral("id"),
                    QStringLiteral("节点编号必须为正整数：%1。").arg(node.id),
                    QStringLiteral("将节点编号修改为大于 0 的唯一整数。"));
            }
            else if (nodesById.contains(node.id))
            {
                modelDataValid = false;
                add(QStringLiteral("NODE_DUPLICATE_ID"), IssueCategory::Model,
                    QStringLiteral("node"), node.id, QStringLiteral("id"),
                    QStringLiteral("节点编号 %1 重复。").arg(node.id),
                    QStringLiteral("合并或重新编号重复节点。"));
            }
            else
            {
                nodesById.insert(node.id, node);
            }

            if (!isFinite(node.x) || !isFinite(node.y))
            {
                modelDataValid = false;
                add(QStringLiteral("NODE_NONFINITE_COORDINATE"), IssueCategory::Model,
                    QStringLiteral("node"), node.id, QStringLiteral("x/y"),
                    QStringLiteral("节点 %1 的坐标不是有限数值。").arg(node.id),
                    QStringLiteral("请输入有限的 X、Y 坐标。"));
            }
        }

        QSet<int> elementIds;
        bool materialDataValid = true;
        for (const Element& element : project.elements)
        {
            bool elementValid = true;
            if (element.id <= 0)
            {
                elementValid = false;
                modelDataValid = false;
                add(QStringLiteral("ELEMENT_INVALID_ID"), IssueCategory::Model,
                    QStringLiteral("element"), element.id, QStringLiteral("id"),
                    QStringLiteral("杆件编号必须为正整数：%1。").arg(element.id),
                    QStringLiteral("将杆件编号修改为大于 0 的唯一整数。"));
            }
            else if (elementIds.contains(element.id))
            {
                elementValid = false;
                modelDataValid = false;
                add(QStringLiteral("ELEMENT_DUPLICATE_ID"), IssueCategory::Model,
                    QStringLiteral("element"), element.id, QStringLiteral("id"),
                    QStringLiteral("杆件编号 %1 重复。").arg(element.id),
                    QStringLiteral("合并或重新编号重复杆件。"));
            }
            else
            {
                elementIds.insert(element.id);
            }

            const bool hasNode1 = nodesById.contains(element.node1);
            const bool hasNode2 = nodesById.contains(element.node2);
            if (!hasNode1 || !hasNode2)
            {
                elementValid = false;
                modelDataValid = false;
                add(QStringLiteral("ELEMENT_UNKNOWN_NODE"), IssueCategory::Model,
                    QStringLiteral("element"), element.id, QStringLiteral("node1/node2"),
                    QStringLiteral("杆件 %1 引用了不存在的节点（%2、%3）。")
                        .arg(element.id).arg(element.node1).arg(element.node2),
                    QStringLiteral("重新选择该杆件的两个有效端点。"));
            }
            if (element.node1 == element.node2)
            {
                elementValid = false;
                modelDataValid = false;
                add(QStringLiteral("ELEMENT_SELF_LOOP"), IssueCategory::Model,
                    QStringLiteral("element"), element.id, QStringLiteral("node1/node2"),
                    QStringLiteral("杆件 %1 的两个端点相同。").arg(element.id),
                    QStringLiteral("选择两个不同节点作为杆件端点。"));
            }
            if (!isFinite(element.E) || !isFinite(element.A) ||
                element.E <= 0.0 || element.A <= 0.0)
            {
                materialDataValid = false;
                elementValid = false;
                add(QStringLiteral("MATERIAL_INVALID_EA"), IssueCategory::MaterialSection,
                    QStringLiteral("element"), element.id, QStringLiteral("E/A"),
                    QStringLiteral("杆件 %1 的弹性模量 E 和截面面积 A 必须均为有限正数。").arg(element.id),
                    QStringLiteral("请由材料与截面模块为每根杆件设置 E>0、A>0。"));
            }
            if (element.nu && (!isFinite(*element.nu) || *element.nu <= -1.0 || *element.nu >= 0.5))
            {
                materialDataValid = false;
                elementValid = false;
                add(QStringLiteral("MATERIAL_INVALID_NU"), IssueCategory::MaterialSection,
                    QStringLiteral("element"), element.id, QStringLiteral("nu"),
                    QStringLiteral("杆件 %1 的泊松比 ν 必须满足 −1 < ν < 0.5。").arg(element.id),
                    QStringLiteral("请由材料与截面模块设置有效泊松比或留空表示未设置。"));
            }

            if (hasNode1 && hasNode2 && element.node1 != element.node2)
            {
                const Node first = nodesById.value(element.node1);
                const Node second = nodesById.value(element.node2);
                if (isFinite(first.x) && isFinite(first.y) &&
                    isFinite(second.x) && isFinite(second.y))
                {
                    const double dx = second.x - first.x;
                    const double dy = second.y - first.y;
                    const double length = std::hypot(dx, dy);
                    const double coordinateScale = std::max(
                        1.0, std::max(std::fabs(first.x), std::max(std::fabs(first.y),
                              std::max(std::fabs(second.x), std::fabs(second.y)))));
                    if (!isFinite(length) || length <= 1.0e-12 * coordinateScale)
                    {
                        elementValid = false;
                        modelDataValid = false;
                        add(QStringLiteral("ELEMENT_ZERO_LENGTH"), IssueCategory::Model,
                            QStringLiteral("element"), element.id, QStringLiteral("length"),
                            QStringLiteral("杆件 %1 长度无效或接近 0。").arg(element.id),
                            QStringLiteral("调整杆件端点坐标，避免重合节点。"));
                    }
                }
            }

            if (!elementValid)
                modelDataValid = false;
        }

        if (project.activeLoadCaseName.trimmed().isEmpty())
        {
            add(QStringLiteral("LOAD_EMPTY_ACTIVE_CASE_NAME"), IssueCategory::Load,
                QStringLiteral("loadCase"), 0, QStringLiteral("activeLoadCaseName"),
                QStringLiteral("当前荷载工况名称为空。"),
                QStringLiteral("请输入非空工况名称。"));
        }

        QSet<QString> caseNames;
        if (!project.activeLoadCaseName.trimmed().isEmpty())
            caseNames.insert(project.activeLoadCaseName.trimmed().toCaseFolded());

        const auto validateLoadList = [&](const QString& caseName, const QVector<Load>& loads) {
            QSet<int> loadedNodes;
            for (const Load& load : loads)
            {
                if (!nodesById.contains(load.nodeId))
                {
                    add(QStringLiteral("LOAD_UNKNOWN_NODE"), IssueCategory::Load,
                        QStringLiteral("load"), load.nodeId, QStringLiteral("nodeId"),
                        QStringLiteral("工况“%1”的荷载引用了不存在的节点 %2。").arg(caseName).arg(load.nodeId),
                        QStringLiteral("删除该荷载或改到已有节点。"));
                }
                if (loadedNodes.contains(load.nodeId))
                {
                    add(QStringLiteral("LOAD_DUPLICATE_NODE"), IssueCategory::Load,
                        QStringLiteral("load"), load.nodeId, QStringLiteral("nodeId"),
                        QStringLiteral("工况“%1”中节点 %2 存在重复荷载记录。").arg(caseName).arg(load.nodeId),
                        QStringLiteral("将同一节点的荷载合并为一个合力。"));
                }
                loadedNodes.insert(load.nodeId);

                const bool componentsFinite = isFinite(load.fx) && isFinite(load.fy);
                if (!componentsFinite)
                {
                    add(QStringLiteral("LOAD_NONFINITE_VALUE"), IssueCategory::Load,
                        QStringLiteral("load"), load.nodeId, QStringLiteral("fx/fy"),
                        QStringLiteral("工况“%1”中节点 %2 的荷载不是有限数值。").arg(caseName).arg(load.nodeId),
                        QStringLiteral("请输入有限的 Fx、Fy。"));
                }
                else if (load.fx == 0.0 && load.fy == 0.0)
                {
                    add(QStringLiteral("LOAD_ZERO_VECTOR"), IssueCategory::Load,
                        QStringLiteral("load"), load.nodeId, QStringLiteral("fx/fy"),
                        QStringLiteral("工况“%1”中节点 %2 的荷载合力为 0；OpenRadioss 不能求解全零荷载工况。")
                            .arg(caseName).arg(load.nodeId),
                        QStringLiteral("输入非零荷载或删除该荷载记录。"));
                }
            }
        };
        validateLoadList(project.activeLoadCaseName, project.loads);
        if (project.loads.isEmpty() && !project.nodes.isEmpty() && !project.elements.isEmpty())
        {
            add(QStringLiteral("LOAD_NO_ACTIVE_LOADS"), IssueCategory::Load,
                QStringLiteral("loadCase"), 0, QStringLiteral("loads"),
                QStringLiteral("当前工况“%1”没有节点荷载，OpenRadioss 无法求解空荷载工况。")
                    .arg(project.activeLoadCaseName),
                QStringLiteral("在当前工况添加至少一个非零节点荷载，或切换到有荷载的工况。"));
        }

        for (const LoadCase& loadCase : project.inactiveLoadCases)
        {
            const QString name = loadCase.name.trimmed();
            if (name.isEmpty())
            {
                add(QStringLiteral("LOAD_EMPTY_CASE_NAME"), IssueCategory::Load,
                    QStringLiteral("loadCase"), 0, QStringLiteral("name"),
                    QStringLiteral("非当前工况中存在空名称。"),
                    QStringLiteral("为每个工况设置唯一名称。"));
            }
            else
            {
                const QString key = name.toCaseFolded();
                if (caseNames.contains(key))
                {
                    add(QStringLiteral("LOAD_DUPLICATE_CASE_NAME"), IssueCategory::Load,
                        QStringLiteral("loadCase"), 0, QStringLiteral("name"),
                        QStringLiteral("荷载工况名称重复：%1。").arg(name),
                        QStringLiteral("工况名称应忽略大小写后仍唯一。"));
                }
                caseNames.insert(key);
            }
            validateLoadList(name, loadCase.loads);
        }

        QHash<int, BoundaryCondition> supports;
        bool boundaryDataValid = true;
        for (const BoundaryCondition& boundary : project.boundaryConditions)
        {
            if (!nodesById.contains(boundary.nodeId))
            {
                boundaryDataValid = false;
                add(QStringLiteral("BOUNDARY_UNKNOWN_NODE"), IssueCategory::BoundaryCondition,
                    QStringLiteral("boundary"), boundary.nodeId, QStringLiteral("nodeId"),
                    QStringLiteral("支座约束引用了不存在的节点 %1。").arg(boundary.nodeId),
                    QStringLiteral("删除该约束或改到已有节点。"));
            }
            if (supports.contains(boundary.nodeId))
            {
                boundaryDataValid = false;
                add(QStringLiteral("BOUNDARY_DUPLICATE_NODE"), IssueCategory::BoundaryCondition,
                    QStringLiteral("boundary"), boundary.nodeId, QStringLiteral("nodeId"),
                    QStringLiteral("节点 %1 存在重复支座约束。").arg(boundary.nodeId),
                    QStringLiteral("每个节点仅保留一条约束记录。"));
            }
            else
            {
                supports.insert(boundary.nodeId, boundary);
            }
            if (!boundary.fixX && !boundary.fixY)
            {
                boundaryDataValid = false;
                add(QStringLiteral("BOUNDARY_NO_RESTRAINT"), IssueCategory::BoundaryCondition,
                    QStringLiteral("boundary"), boundary.nodeId, QStringLiteral("fixX/fixY"),
                    QStringLiteral("节点 %1 的约束未固定任何自由度。").arg(boundary.nodeId),
                    QStringLiteral("至少固定 X 或 Y 自由度；完全自由时删除该约束。"));
            }
        }

        if (options.checkSolverConfiguration)
        {
            const QString solverName = project.solver.solverName.trimmed();
            const bool supportedSolver =
                solverName.contains(QStringLiteral("openradioss"), Qt::CaseInsensitive) ||
                solverName.contains(QStringLiteral("opencourant"), Qt::CaseInsensitive);
            if (!supportedSolver)
            {
                add(QStringLiteral("SOLVER_UNSUPPORTED_NAME"), IssueCategory::Solver,
                    QStringLiteral("solver"), 0, QStringLiteral("solverName"),
                    QStringLiteral("当前仅支持 OpenRadioss 或其兼容分支 OpenCourant，配置为：%1。")
                        .arg(project.solver.solverName),
                    QStringLiteral("将求解器名称设为 OpenRadioss 或 OpenCourant。"));
            }
            const QString starterPath = project.solver.executablePath.trimmed();
            if (starterPath.isEmpty())
            {
                if (!options.allowExecutableAutoDetection)
                {
                    add(QStringLiteral("SOLVER_EMPTY_EXECUTABLE"), IssueCategory::Solver,
                        QStringLiteral("solver"), 0, QStringLiteral("executablePath"),
                        QStringLiteral("尚未配置求解器程序路径。"),
                        QStringLiteral("在求解设置中指定 OpenRadioss Starter 可执行文件。"));
                }
            }
            else if (options.checkFilesystemPaths &&
                     !QFileInfo(starterPath).exists() && !QDir(starterPath).exists())
            {
                add(QStringLiteral("SOLVER_EXECUTABLE_NOT_FOUND"), IssueCategory::Filesystem,
                    QStringLiteral("solver"), 0, QStringLiteral("executablePath"),
                    QStringLiteral("找不到求解器程序或目录：%1。").arg(starterPath),
                    QStringLiteral("检查路径和文件访问权限。"));
            }
            const QString enginePath = project.solver.enginePath.trimmed();
            if (!enginePath.isEmpty() && options.checkFilesystemPaths &&
                !QFileInfo(enginePath).exists() && !QDir(enginePath).exists())
            {
                add(QStringLiteral("SOLVER_ENGINE_NOT_FOUND"), IssueCategory::Filesystem,
                    QStringLiteral("solver"), 0, QStringLiteral("enginePath"),
                    QStringLiteral("找不到 Engine 程序或目录：%1。").arg(enginePath),
                    QStringLiteral("检查路径和文件访问权限。"));
            }

            const QString workingDirectory = project.solver.workingDirectory.trimmed();
            if (workingDirectory.isEmpty() && !options.allowDefaultWorkingDirectory)
            {
                add(QStringLiteral("SOLVER_EMPTY_WORKDIR"), IssueCategory::Solver,
                    QStringLiteral("solver"), 0, QStringLiteral("workingDirectory"),
                    QStringLiteral("尚未配置求解工作目录。"),
                    QStringLiteral("指定一个存在且可写的求解工作目录。"));
            }
            else if (!workingDirectory.isEmpty() && options.checkFilesystemPaths &&
                     !QDir(workingDirectory).exists())
            {
                add(QStringLiteral("SOLVER_WORKDIR_NOT_FOUND"), IssueCategory::Filesystem,
                    QStringLiteral("solver"), 0, QStringLiteral("workingDirectory"),
                    QStringLiteral("求解工作目录不存在：%1。").arg(workingDirectory),
                    QStringLiteral("创建目录或重新选择工作目录。"));
            }

            const bool inputNameValid = isPlainFileName(project.solver.inputFileName);
            if (!inputNameValid)
            {
                add(QStringLiteral("SOLVER_INVALID_INPUT_FILE"), IssueCategory::Solver,
                    QStringLiteral("solver"), 0, QStringLiteral("inputFileName"),
                    QStringLiteral("求解输入文件名无效：%1。").arg(project.solver.inputFileName),
                    QStringLiteral("只填写工作目录内的文件名，不要包含目录或 ..。"));
            }
            const bool outputNameValid = isPlainFileName(project.solver.outputFileName);
            if (!outputNameValid)
            {
                add(QStringLiteral("SOLVER_INVALID_OUTPUT_FILE"), IssueCategory::Solver,
                    QStringLiteral("solver"), 0, QStringLiteral("outputFileName"),
                    QStringLiteral("求解结果文件名无效：%1。").arg(project.solver.outputFileName),
                    QStringLiteral("只填写工作目录内的文件名，不要包含目录或 ..。"));
            }
            if (inputNameValid && outputNameValid &&
                project.solver.inputFileName.compare(project.solver.outputFileName,
                                                     Qt::CaseInsensitive) == 0)
            {
                add(QStringLiteral("SOLVER_SAME_INPUT_OUTPUT"), IssueCategory::Solver,
                    QStringLiteral("solver"), 0, QStringLiteral("inputFileName/outputFileName"),
                    QStringLiteral("求解输入文件与结果文件不能同名。"),
                    QStringLiteral("为输入和结果文件分别指定不同文件名。"));
            }

            const QString method = project.solver.analysisMethod.trimmed();
            if (!method.isEmpty() &&
                method.compare(QStringLiteral("dynamic-relaxation"), Qt::CaseInsensitive) != 0 &&
                method.compare(QStringLiteral("implicit-linear"), Qt::CaseInsensitive) != 0)
            {
                add(QStringLiteral("SOLVER_UNSUPPORTED_METHOD"), IssueCategory::Solver,
                    QStringLiteral("solver"), 0, QStringLiteral("analysisMethod"),
                    QStringLiteral("不支持的分析方式：%1。").arg(method),
                    QStringLiteral("选择 dynamic-relaxation 或 implicit-linear。"));
            }
            if (project.solver.threads < 1)
            {
                add(QStringLiteral("SOLVER_INVALID_THREADS"), IssueCategory::Solver,
                    QStringLiteral("solver"), 0, QStringLiteral("threads"),
                    QStringLiteral("求解线程数必须不小于 1。"),
                    QStringLiteral("将线程数设置为正整数。"));
            }
            if (project.solver.timeoutSeconds < 1)
            {
                add(QStringLiteral("SOLVER_INVALID_TIMEOUT"), IssueCategory::Solver,
                    QStringLiteral("solver"), 0, QStringLiteral("timeoutSeconds"),
                    QStringLiteral("求解超时时间必须不小于 1 秒。"),
                    QStringLiteral("将超时时间设置为正整数秒。"));
            }
            if (!isFinite(project.solver.density) || project.solver.density < 0.0 ||
                !isFinite(project.solver.relaxationPeriod) || project.solver.relaxationPeriod < 0.0 ||
                !isFinite(project.solver.relaxationTime) || project.solver.relaxationTime < 0.0)
            {
                add(QStringLiteral("SOLVER_INVALID_NUMERIC_PARAMETER"), IssueCategory::Solver,
                    QStringLiteral("solver"), 0,
                    QStringLiteral("density/relaxationPeriod/relaxationTime"),
                    QStringLiteral("密度、动力松弛周期和总时长必须为非负有限数。"),
                    QStringLiteral("修正求解分析参数或填写 0 使用默认值。"));
            }
        }

        if (!modelDataValid || !materialDataValid || !boundaryDataValid ||
            project.nodes.isEmpty() || project.elements.isEmpty())
        {
            return issues;
        }

        // 每个杆件连通分量分别检查约束后的有效刚度矩阵秩，避免支座数量
        // 掩盖内部机构，也避免另一分量的支座掩盖未约束分量。
        QHash<int, QVector<int>> adjacency;
        for (const Element& element : project.elements)
        {
            adjacency[element.node1].append(element.node2);
            adjacency[element.node2].append(element.node1);
        }

        QSet<int> visited;
        for (const Node& startNode : project.nodes)
        {
            if (visited.contains(startNode.id))
                continue;

            QVector<int> component{startNode.id};
            visited.insert(startNode.id);
            for (int index = 0; index < component.size(); ++index)
            {
                const int id = component[index];
                for (const int neighbor : adjacency.value(id))
                {
                    if (!visited.contains(neighbor))
                    {
                        visited.insert(neighbor);
                        component.append(neighbor);
                    }
                }
            }

            QHash<int, int> xDof;
            QHash<int, int> yDof;
            int freeDofCount = 0;
            for (const int nodeId : component)
            {
                const BoundaryCondition boundary = supports.value(nodeId);
                if (!boundary.fixX)
                    xDof.insert(nodeId, freeDofCount++);
                if (!boundary.fixY)
                    yDof.insert(nodeId, freeDofCount++);
            }
            if (freeDofCount == 0)
                continue;

            QVector<double> stiffness(freeDofCount * freeDofCount, 0.0);
            QSet<int> componentSet;
            for (const int nodeId : component)
                componentSet.insert(nodeId);

            for (const Element& element : project.elements)
            {
                if (!componentSet.contains(element.node1))
                    continue;
                const Node first = nodesById.value(element.node1);
                const Node second = nodesById.value(element.node2);
                const double dx = second.x - first.x;
                const double dy = second.y - first.y;
                const double length = std::hypot(dx, dy);
                const double c = dx / length;
                const double s = dy / length;
                const double factor = element.E * element.A / length;
                const double local[4][4] = {
                    { c * c,  c * s, -c * c, -c * s },
                    { c * s,  s * s, -c * s, -s * s },
                    {-c * c, -c * s,  c * c,  c * s },
                    {-c * s, -s * s,  c * s,  s * s }
                };
                const int globalDofs[4] = {
                    xDof.value(element.node1, -1),
                    yDof.value(element.node1, -1),
                    xDof.value(element.node2, -1),
                    yDof.value(element.node2, -1)
                };
                for (int row = 0; row < 4; ++row)
                {
                    if (globalDofs[row] < 0)
                        continue;
                    for (int col = 0; col < 4; ++col)
                    {
                        if (globalDofs[col] < 0)
                            continue;
                        stiffness[globalDofs[row] * freeDofCount + globalDofs[col]] +=
                            factor * local[row][col];
                    }
                }
            }

            const int rank = numericRank(stiffness, freeDofCount, options.singularityTolerance);
            if (rank < freeDofCount)
            {
                add(QStringLiteral("STRUCTURE_SINGULAR_OR_MECHANISM"), IssueCategory::Structure,
                    QStringLiteral("component"), startNode.id, QStringLiteral("stiffness"),
                    QStringLiteral("节点 %1 所在连通分量的有效刚度矩阵秩不足（自由度 %2，秩 %3），"
                                   "约束不足或存在内部机构。")
                        .arg(startNode.id).arg(freeDofCount).arg(rank),
                    QStringLiteral("检查该分量的支座约束、杆件连接和几何布置，消除刚体位移或机构自由度。"));
            }
        }

        return issues;
    }

    bool InputValidator::canSolve(const TASProject& project,
                                  QVector<ValidationIssue>* issues,
                                  const ValidationOptions& options)
    {
        const QVector<ValidationIssue> result = validate(project, options);
        if (issues)
            *issues = result;
        return !hasErrors(result);
    }

    bool InputValidator::hasErrors(const QVector<ValidationIssue>& issues)
    {
        for (const ValidationIssue& issue : issues)
        {
            if (issue.severity == IssueSeverity::Error)
                return true;
        }
        return false;
    }

    QString InputValidator::severityKey(IssueSeverity severity)
    {
        switch (severity)
        {
        case IssueSeverity::Info: return QStringLiteral("info");
        case IssueSeverity::Warning: return QStringLiteral("warning");
        case IssueSeverity::Error: return QStringLiteral("error");
        }
        return QStringLiteral("unknown");
    }

    QString InputValidator::categoryKey(IssueCategory category)
    {
        switch (category)
        {
        case IssueCategory::Project: return QStringLiteral("project");
        case IssueCategory::Model: return QStringLiteral("model");
        case IssueCategory::MaterialSection: return QStringLiteral("material-section");
        case IssueCategory::Load: return QStringLiteral("load");
        case IssueCategory::BoundaryCondition: return QStringLiteral("boundary-condition");
        case IssueCategory::Structure: return QStringLiteral("structure");
        case IssueCategory::Solver: return QStringLiteral("solver");
        case IssueCategory::Filesystem: return QStringLiteral("filesystem");
        }
        return QStringLiteral("unknown");
    }
}
