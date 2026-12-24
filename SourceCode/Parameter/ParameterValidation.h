#pragma once

#include "Common/TASProject.h"
#include <QSet>
#include <cmath>
#include <optional>

namespace TAS::ParameterValidation
{
    inline bool positive(double value)
    {
        return std::isfinite(value) && value > 0;
    }

    // 可选的各向同性弹性材料参数。零是合法的泊松比。
    inline bool validPoisson(const std::optional<double>& nu)
    {
        return !nu || (std::isfinite(*nu) && *nu > -1.0 && *nu < 0.5);
    }

    // 只检查本次移动直接影响的杆件，其余拓扑问题由求解前的完整校验处理。
    inline QString coordinateError(const TASProject& project, const Node& candidate)
    {
        if (!std::isfinite(candidate.x) || !std::isfinite(candidate.y))
            return QString("节点 %1 的 X、Y 坐标必须是有限数。").arg(candidate.id);

        QSet<int> coincident;
        for (const auto& node : project.nodes)
            if (node.x == candidate.x && node.y == candidate.y)
                coincident.insert(node.id);

        for (const auto& e : project.elements)
        {
            if ((e.node1 == candidate.id && coincident.contains(e.node2)) ||
                (e.node2 == candidate.id && coincident.contains(e.node1)))
            {
                return QString("节点 %1 的位置会使杆件 %2 长度为 0，请修改坐标。")
                    .arg(candidate.id).arg(e.id);
            }
        }
        return {};
    }
}
