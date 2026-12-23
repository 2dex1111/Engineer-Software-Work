#pragma once

#include "Common/TASProject.h"

#include <QString>
#include <QStringList>
#include <QVector>

namespace TAS
{
    /**
     * @brief 带变形坐标的节点（后处理视图专用）。
     *
     * xDeformed/yDeformed 已按放大系数叠加位移，供变形图绘制使用；
     * x/y 保留原始坐标，便于同时绘制未变形轮廓。
     */
    struct DisplacedNode
    {
        int id = 0;
        double x = 0.0;
        double y = 0.0;
        double ux = 0.0;
        double uy = 0.0;
        double xDeformed = 0.0;
        double yDeformed = 0.0;
        double magnitude = 0.0;
    };

    /**
     * @brief 结果摘要统计，供界面汇总区与报告使用。
     *
     * 约定：轴力受拉为正、受压为负（与 TAS::ElementResult 一致）。
     */
    struct ResultSummary
    {
        bool hasResults = false;

        int nodeResultCount = 0;
        int elementResultCount = 0;

        /** 模型中有、但结果中没有对应条目的节点/杆件数量。 */
        int missingNodeResultCount = 0;
        int missingElementResultCount = 0;

        /** 合位移最大的节点及其位移值（模长）。 */
        int maxDisplacementNode = 0;
        double maxDisplacement = 0.0;

        /** 水平/竖向位移绝对值最大的节点，保留原始符号。 */
        int maxDxNode = 0;
        double maxDx = 0.0;
        int maxDyNode = 0;
        double maxDy = 0.0;

        /** 最大拉力（正值）与最大压力（负值）及其对应杆件。 */
        int maxTensionElement = 0;
        double maxTension = 0.0;
        int maxCompressionElement = 0;
        double maxCompression = 0.0;

        int tensionCount = 0;
        int compressionCount = 0;
        int zeroForceCount = 0;
    };

    /**
     * @brief 结果数据的统计、变形几何换算与合法性校验。
     *
     * 本类只做纯数据处理，不依赖界面，便于单元测试；界面直接复用其结果。
     */
    class ResultAnalyzer
    {
    public:
        /** 工程中是否存在任何节点/杆件结果。 */
        static bool hasResults(const TASProject& project);

        /** 汇总位移与轴力极值、拉压杆数量等指标。 */
        static ResultSummary summarize(const TASProject& project);

        /** 节点合位移模长。 */
        static double displacementMagnitude(const NodeResult& result);

        /**
         * @brief 生成带变形坐标的节点列表。
         * @param scale 变形放大系数（1.0 表示真实位移比例）。
         * @note 结果缺失的节点位移按 0 处理，缺失情况由 validate() 报告。
         */
        static QVector<DisplacedNode> displacedGeometry(const TASProject& project, double scale);

        /**
         * @brief 推荐变形放大系数：让最大位移约占模型外包对角线长度的 10%。
         * @return 已按 1/2/5×10^n 取整并限制在 [1e-3, 1e6] 内；无结果时返回 1.0。
         */
        static double suggestScale(const TASProject& project);

        /**
         * @brief 校验结果数据与模型是否一致、数值是否有效。
         * @return 问题描述列表；为空表示校验通过（含“尚未求解”的情况需要调用方区分）。
         */
        static QStringList validate(const TASProject& project);

        /** 数值格式化：位移/轴力表格与提示统一使用。 */
        static QString formatNumber(double value, int precision = 6);
    };
}
