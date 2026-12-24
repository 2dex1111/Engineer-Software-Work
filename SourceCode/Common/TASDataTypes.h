#pragma once

#include <QString>
#include <QVector>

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
     * @note 当前 v1 数据模型按杆件存储 E/A；后续若需要材料库/截面库，
     *       由成员3在兼容旧工程文件的前提下扩展。
     */
    struct Element
    {
        int id = 0;
        int node1 = 0;
        int node2 = 0;
        double E = 0.0;
        double A = 0.0;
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
        QString executablePath;
        QString workingDirectory;
        QString inputFileName = QStringLiteral("tas_model_0000.rad");
        QString outputFileName = QStringLiteral("tas_results.txt");
    };
}

