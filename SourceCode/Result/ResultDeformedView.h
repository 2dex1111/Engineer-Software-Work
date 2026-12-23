#pragma once

#include "Common/TASProject.h"
#include "Result/ResultAnalyzer.h"

#include <QHash>
#include <QWidget>

namespace TAS
{
    /**
     * @brief 桁架变形图：叠加未变形轮廓与按轴力着色的变形轮廓。
     *
     * 颜色约定：受拉为红色、受压为蓝色、零杆/无结果为灰色；节点缺失结果时按 0 位移绘制。
     * 该视图只做绘制，不修改工程数据。
     */
    class ResultDeformedView : public QWidget
    {
        Q_OBJECT
    public:
        explicit ResultDeformedView(QWidget* parent = nullptr);

        void setProject(const TASProject& project);
        const TASProject& project() const { return m_project; }

        void setScale(double scale);
        double scale() const { return m_scale; }

        void setShowUndeformed(bool show);
        bool showUndeformed() const { return m_showUndeformed; }

        void setShowNodeIds(bool show);
        bool showNodeIds() const { return m_showNodeIds; }

        /** 当前绘制使用的变形节点（含缩放后的坐标），供测试检查。 */
        const QVector<DisplacedNode>& displacedNodes() const { return m_nodes; }

        QSize minimumSizeHint() const override;
        QSize sizeHint() const override;

    protected:
        void paintEvent(QPaintEvent* event) override;

    private:
        void rebuild();

        TASProject m_project;
        QVector<DisplacedNode> m_nodes;
        QHash<int, ElementResult> m_elementResults;
        double m_scale = 1.0;
        bool m_showUndeformed = true;
        bool m_showNodeIds = true;
    };
}
