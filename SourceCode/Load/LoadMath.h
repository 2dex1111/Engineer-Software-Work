#pragma once

#include <cmath>
#include <vector>
#include <algorithm>

namespace TAS::LoadMath
{
    // 只依赖 C++17，可在没有 Qt 的环境单独运行数学核心测试。
    inline bool validComponents(double fx, double fy)
    {
        return std::isfinite(fx) && std::isfinite(fy) &&
               (fx != 0.0 || fy != 0.0) && std::isfinite(std::hypot(fx, fy));
    }

    // 从 +X 轴逆时针计角，允许任意有限角度；荷载大小须为正。
    inline bool fromPolar(double magnitude, double degrees, double& fx, double& fy)
    {
        if (!std::isfinite(magnitude) || magnitude <= 0.0 || !std::isfinite(degrees))
            return false;
        const double normalized = std::remainder(degrees, 360.0);
        const double radians = normalized * (std::acos(-1.0) / 180.0);
        double c = std::cos(radians), s = std::sin(radians);
        // 仅对数学上精确的坐标轴角度消除浮点残差。
        if (normalized == 90.0 || normalized == -90.0) c = 0.0;
        if (normalized == 0.0 || std::abs(normalized) == 180.0) s = 0.0;
        const double x = magnitude * c, y = magnitude * s;
        if (!validComponents(x, y)) return false;
        fx = x; fy = y;
        return true;
    }

    struct SupportPoint
    {
        double x, y;
        bool fixX, fixY;
    };

    // 每个连通分量：平移约束 X/Y 均存在，且同方向约束在垂直方向上有不同位置。
    // 这等价于二维刚体约束矩阵 rank=3；单独节点只有两种平移自由度。
    // 仅检查刚体自由度，不替代刚度矩阵奇异性/内部机构检查。
    inline bool restrainsRigidBody(const std::vector<SupportPoint>& points)
    {
        if (points.empty()) return false;
        if (points.size() == 1)
            return std::isfinite(points[0].x) && std::isfinite(points[0].y) &&
                   points[0].fixX && points[0].fixY;
        bool haveX = false, haveY = false, rotationX = false, rotationY = false;
        double firstY = 0.0, firstX = 0.0;
        for (const auto& p : points)
        {
            if (!std::isfinite(p.x) || !std::isfinite(p.y)) return false;
            if (p.fixX)
            {
                if (!haveX) firstY = p.y;
                else if (p.y != firstY) rotationX = true;
                haveX = true;
            }
            if (p.fixY)
            {
                if (!haveY) firstX = p.x;
                else if (p.x != firstX) rotationY = true;
                haveY = true;
            }
        }
        return haveX && haveY && (rotationX || rotationY);
    }
}
