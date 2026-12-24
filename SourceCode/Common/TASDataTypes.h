#pragma once

#include <QString>
#include <QVector>

#include <optional>

namespace TAS
{
    /**
     * @brief 二维桁架节点。x、y 使用工程单位体系中的长度单位。
     */
    struct Node
    {
        int id = 0;
        double x = 0.0;
        double y = 0.0;
    };

    /**
     * @brief 二维桁架杆件。E、A 为材料/截面参数，单位分别对应模量与面积。
     * @note 按杆件存储 E/A；可选泊松比 nu 缺省表示未设置，显式 0 是合法值。
     */
    struct Element
    {
        int id = 0;
        int node1 = 0;
        int node2 = 0;
        double E = 0.0;
        double A = 0.0;
        /** 可选泊松比；旧工程缺省该字段时为 std::nullopt。 */
        std::optional<double> nu;
    };

    /**
     * @brief 节点集中荷载（Fx、Fy），方向为全局坐标正向。
     */
    struct Load
    {
        int nodeId = 0;
        double fx = 0.0;
        double fy = 0.0;
    };

    /** @brief 非当前荷载工况。当前工况的荷载仍存于 TASProject::loads。 */
    struct LoadCase
    {
        QString name;
        QVector<Load> loads;
    };

    /**
     * @brief 节点自由度约束。二维理想桁架仅考虑 X、Y 平动自由度。
     */
    struct BoundaryCondition
    {
        int nodeId = 0;
        bool fixX = false;
        bool fixY = false;
    };

    /**
     * @brief 节点位移结果。
     */
    struct NodeResult
    {
        int nodeId = 0;
        double ux = 0.0;
        double uy = 0.0;
    };

    /**
     * @brief 杆件轴力结果。约定：受拉为正、受压为负。
     */
    struct ElementResult
    {
        int elementId = 0;
        double axialForce = 0.0;
    };

    /**
     * @brief 求解器配置。OpenRadioss 为当前已确认的求解器；
     *        其余路径/文件名由成员5的求解器适配层按实际环境填写。
     */
    struct SolverSettings
    {
        QString solverName = QStringLiteral("OpenRadioss");
        /** OpenRadioss Starter（Runname_0000.rad）可执行文件。为空时尝试从环境变量/PATH 自动探测。 */
        QString executablePath;
        /** OpenRadioss Engine（Runname_0001.rad）可执行文件。为空时尝试与 Starter 同目录自动探测。 */
        QString enginePath;
        QString workingDirectory;
        QString inputFileName = QStringLiteral("tas_model_0000.rad");
        QString outputFileName = QStringLiteral("tas_results.tasres");
        /** 分析方式："dynamic-relaxation"（默认，显式动力松弛）或 "implicit-linear"（需要 MUMPS）。 */
        QString analysisMethod = QStringLiteral("dynamic-relaxation");
        /** 材料密度；单位为当前工程单位体系（m-N-Pa: kg/m3，mm-N-MPa: t/mm3）。0 表示按单位体系取默认值。 */
        double density = 0.0;
        /** 动力松弛阻尼周期（s）；0 表示按模型质量/刚度自动估算。 */
        double relaxationPeriod = 0.0;
        /** 动力松弛总时长（s）；0 表示按阻尼周期自动估算。 */
        double relaxationTime = 0.0;
        int threads = 1;
        int timeoutSeconds = 300;
    };
}
