#include "Load/LoadConditionService.h"
#include "Load/LoadMath.h"
#include "Common/ProjectManager.h"

#include <QHash>
#include <QSet>
#include <QVector>

namespace TAS
{
    namespace
    {
        bool fail(QString* error, const QString& message)
        {
            if (error) *error = message;
            return false;
        }

        bool nodeExists(const TASProject& project, int id)
        {
            for (const auto& n : project.nodes)
                if (n.id == id) return true;
            return false;
        }

        int caseIndex(const TASProject& project, const QString& name)
        {
            for (int i = 0; i < project.inactiveLoadCases.size(); ++i)
                if (project.inactiveLoadCases[i].name.compare(name, Qt::CaseInsensitive) == 0)
                    return i;
            return -1;
        }
    }

    void LoadConditionService::changed(bool invalidateResults)
    {
        if (invalidateResults)
        {
            m_manager.mutableProject().nodeResults.clear();
            m_manager.mutableProject().elementResults.clear();
        }
        m_manager.markModified();
    }

    bool LoadConditionService::setLoad(int row, const Load& load, QString* error)
    {
        auto& p = m_manager.mutableProject();
        if (row < -1 || row >= p.loads.size()) return fail(error, QStringLiteral("荷载行无效。"));
        if (!nodeExists(p, load.nodeId)) return fail(error, QStringLiteral("荷载节点 %1 不存在。").arg(load.nodeId));
        if (!LoadMath::validComponents(load.fx, load.fy))
            return fail(error, QStringLiteral("荷载分量及合力必须为有限数值，且合力不能为零。"));
        for (int i = 0; i < p.loads.size(); ++i)
            if (i != row && p.loads[i].nodeId == load.nodeId)
                return fail(error, QStringLiteral("该节点在当前工况已有荷载，请选择该行编辑合力。"));
        if (row == -1) p.loads.append(load);
        else p.loads[row] = load;
        changed(true);
        return true;
    }

    bool LoadConditionService::removeLoad(int row, QString* error)
    {
        auto& loads = m_manager.mutableProject().loads;
        if (row < 0 || row >= loads.size()) return fail(error, QStringLiteral("请选择有效的荷载行。"));
        loads.removeAt(row);
        changed(true);
        return true;
    }

    bool LoadConditionService::setBoundary(int row, const BoundaryCondition& bc, QString* error)
    {
        auto& p = m_manager.mutableProject();
        if (row < -1 || row >= p.boundaryConditions.size()) return fail(error, QStringLiteral("约束行无效。"));
        if (!nodeExists(p, bc.nodeId)) return fail(error, QStringLiteral("约束节点 %1 不存在。").arg(bc.nodeId));
        if (!bc.fixX && !bc.fixY) return fail(error, QStringLiteral("至少固定一个自由度；完全自由请删除约束。"));
        for (int i = 0; i < p.boundaryConditions.size(); ++i)
            if (i != row && p.boundaryConditions[i].nodeId == bc.nodeId)
                return fail(error, QStringLiteral("该节点已有约束，请选择该行编辑。"));
        if (row == -1) p.boundaryConditions.append(bc);
        else p.boundaryConditions[row] = bc;
        changed(true);
        return true;
    }

    bool LoadConditionService::removeBoundary(int row, QString* error)
    {
        auto& b = m_manager.mutableProject().boundaryConditions;
        if (row < 0 || row >= b.size()) return fail(error, QStringLiteral("请选择有效的约束行。"));
        b.removeAt(row);
        changed(true);
        return true;
    }

    QStringList LoadConditionService::caseNames(const TASProject& p)
    {
        QStringList names{p.activeLoadCaseName};
        for (const auto& item : p.inactiveLoadCases) names.append(item.name);
        return names;
    }

    bool LoadConditionService::uniqueCaseName(const QString& name, bool allowActive, QString* error) const
    {
        const auto& p = m_manager.project();
        if (name.isEmpty()) return fail(error, QStringLiteral("工况名称不能为空。"));
        if (caseIndex(p, name) >= 0 ||
            (!allowActive && p.activeLoadCaseName.compare(name, Qt::CaseInsensitive) == 0))
            return fail(error, QStringLiteral("工况名称已存在。"));
        return true;
    }

    bool LoadConditionService::createCase(const QString& name, QString* error)
    {
        const QString trimmed = name.trimmed();
        if (!uniqueCaseName(trimmed, false, error)) return false;
        auto& p = m_manager.mutableProject();
        p.inactiveLoadCases.append(LoadCase{p.activeLoadCaseName, p.loads});
        p.activeLoadCaseName = trimmed;
        p.loads.clear();
        changed(true);
        return true;
    }

    bool LoadConditionService::switchCase(const QString& name, QString* error)
    {
        auto& p = m_manager.mutableProject();
        if (p.activeLoadCaseName.compare(name, Qt::CaseInsensitive) == 0) return true;
        const int i = caseIndex(p, name);
        if (i < 0) return fail(error, QStringLiteral("工况不存在。"));
        const LoadCase next = p.inactiveLoadCases.takeAt(i);
        p.inactiveLoadCases.append(LoadCase{p.activeLoadCaseName, p.loads});
        p.activeLoadCaseName = next.name;
        p.loads = next.loads;
        changed(true);
        return true;
    }

    bool LoadConditionService::renameActiveCase(const QString& name, QString* error)
    {
        const QString trimmed = name.trimmed();
        if (!uniqueCaseName(trimmed, true, error)) return false;
        auto& p = m_manager.mutableProject();
        if (p.activeLoadCaseName == trimmed) return true;
        p.activeLoadCaseName = trimmed;
        changed(false);
        return true;
    }

    bool LoadConditionService::removeActiveCase(QString* error)
    {
        auto& p = m_manager.mutableProject();
        if (p.inactiveLoadCases.isEmpty()) return fail(error, QStringLiteral("至少保留一个荷载工况。"));
        const LoadCase next = p.inactiveLoadCases.takeAt(0);
        p.activeLoadCaseName = next.name;
        p.loads = next.loads;
        changed(true);
        return true;
    }

    QStringList LoadConditionService::validateLoads(const TASProject& p, const QVector<Load>& loads)
    {
        QStringList errors;
        QSet<int> existing;
        for (const auto& n : p.nodes) existing.insert(n.id);
        QSet<int> seen;
        for (const auto& load : loads)
        {
            if (!existing.contains(load.nodeId))
                errors << QStringLiteral("荷载引用不存在节点 %1。").arg(load.nodeId);
            if (seen.contains(load.nodeId))
                errors << QStringLiteral("节点 %1 有重复荷载记录，请合并为合力。").arg(load.nodeId);
            seen.insert(load.nodeId);
            if (!LoadMath::validComponents(load.fx, load.fy))
                errors << QStringLiteral("节点 %1 荷载无效（零值或非有限数）。").arg(load.nodeId);
        }
        return errors; // 空工况可保存；无外力不是物理上的非法输入。
    }

    QStringList LoadConditionService::validateBoundaries(const TASProject& p)
    {
        QStringList errors;
        QHash<int, Node> nodes;
        for (const auto& n : p.nodes) nodes.insert(n.id, n);
        QHash<int, BoundaryCondition> supports;
        for (const auto& bc : p.boundaryConditions)
        {
            if (!nodes.contains(bc.nodeId))
                errors << QStringLiteral("约束引用不存在节点 %1。").arg(bc.nodeId);
            if (supports.contains(bc.nodeId))
                errors << QStringLiteral("节点 %1 有重复约束记录。").arg(bc.nodeId);
            if (!bc.fixX && !bc.fixY)
                errors << QStringLiteral("节点 %1 约束未固定任何自由度。").arg(bc.nodeId);
            supports.insert(bc.nodeId, bc);
        }
        if (nodes.isEmpty())
        {
            errors << QStringLiteral("没有节点，无法检查支座约束。");
            return errors;
        }

        // 按杆件连通分量分别检查，避免不同结构的支座数量掩盖刚体运动。
        QHash<int, QVector<int>> neighbors;
        for (const auto& e : p.elements)
            if (nodes.contains(e.node1) && nodes.contains(e.node2))
            {
                neighbors[e.node1].append(e.node2);
                neighbors[e.node2].append(e.node1);
            }
        QSet<int> visited;
        for (const Node& start : p.nodes)
        {
            if (visited.contains(start.id)) continue;
            QVector<int> queue{start.id};
            visited.insert(start.id);
            std::vector<LoadMath::SupportPoint> points;
            for (int i = 0; i < queue.size(); ++i)
            {
                const int id = queue[i];
                const Node n = nodes.value(id);
                const BoundaryCondition bc = supports.value(id);
                points.push_back({n.x, n.y, bc.fixX, bc.fixY});
                for (int next : neighbors.value(id))
                    if (!visited.contains(next))
                    {
                        visited.insert(next);
                        queue.append(next);
                    }
            }
            if (!LoadMath::restrainsRigidBody(points))
                errors << QStringLiteral("节点 %1 所在连通分量约束明显不足，存在刚体平移/转动风险。").arg(start.id);
        }
        return errors;
    }

    QStringList LoadConditionService::validateActiveCase(const TASProject& p)
    {
        QStringList errors = validateLoads(p, p.loads);
        errors.append(validateBoundaries(p));
        return errors;
    }

    QStringList LoadConditionService::validateAllCases(const TASProject& p)
    {
        QStringList errors = validateBoundaries(p);
        const auto add = [&errors, &p](const QString& name, const QVector<Load>& loads) {
            for (const QString& error : validateLoads(p, loads))
                errors << QStringLiteral("[%1] %2").arg(name, error);
        };
        add(p.activeLoadCaseName, p.loads);
        for (const LoadCase& item : p.inactiveLoadCases) add(item.name, item.loads);
        return errors;
    }
}
