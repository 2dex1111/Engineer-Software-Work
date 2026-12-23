#include "Result/ResultDeformedView.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>
#include <QPointF>
#include <QRectF>

#include <algorithm>
#include <cmath>

namespace TAS
{
    namespace
    {
        const QColor kTensionColor(192, 57, 43);
        const QColor kCompressionColor(31, 111, 178);
        const QColor kZeroColor(120, 120, 120);
        const QColor kUndeformedColor(150, 150, 150);
        const QColor kNodeColor(60, 60, 60);

        constexpr double kForceTolerance = 1e-9;

        /** 模型坐标（y 向上）→ 屏幕坐标（y 向下）。 */
        QPointF mapToScreen(const QPointF& model, const QRectF& target, const QRectF& bounds, double factor)
        {
            const double x = target.left() + (model.x() - bounds.left()) * factor;
            const double y = target.bottom() - (model.y() - bounds.top()) * factor;
            return QPointF(x, y);
        }
    }

    ResultDeformedView::ResultDeformedView(QWidget* parent)
        : QWidget(parent)
    {
        setObjectName(QStringLiteral("resultDeformedView"));
        setAutoFillBackground(true);
        setMinimumHeight(320);
    }

    QSize ResultDeformedView::minimumSizeHint() const
    {
        return QSize(420, 300);
    }

    QSize ResultDeformedView::sizeHint() const
    {
        return QSize(720, 460);
    }

    void ResultDeformedView::setProject(const TASProject& project)
    {
        m_project = project;
        rebuild();
        update();
    }

    void ResultDeformedView::setScale(double scale)
    {
        const double bounded = std::min(std::max(scale, 1e-3), 1e6);
        if (qFuzzyCompare(m_scale, bounded))
            return;
        m_scale = bounded;
        rebuild();
        update();
    }

    void ResultDeformedView::setShowUndeformed(bool show)
    {
        if (m_showUndeformed == show)
            return;
        m_showUndeformed = show;
        update();
    }

    void ResultDeformedView::setShowNodeIds(bool show)
    {
        if (m_showNodeIds == show)
            return;
        m_showNodeIds = show;
        update();
    }

    void ResultDeformedView::rebuild()
    {
        m_elementResults.clear();
        for (const ElementResult& result : m_project.elementResults)
            m_elementResults.insert(result.elementId, result);

        m_nodes = ResultAnalyzer::displacedGeometry(m_project, m_scale);
    }

    void ResultDeformedView::paintEvent(QPaintEvent* event)
    {
        Q_UNUSED(event)

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QRectF canvas = rect();
        painter.fillRect(canvas, QColor(252, 252, 252));
        painter.setPen(QPen(QColor(220, 220, 220)));
        painter.drawRect(canvas.adjusted(0.5, 0.5, -0.5, -0.5));

        if (m_project.nodes.isEmpty())
        {
            painter.setPen(QColor(120, 120, 120));
            painter.drawText(canvas, Qt::AlignCenter,
                             QStringLiteral("暂无模型数据：请先在“模型管理”中建立或导入桁架模型。"));
            return;
        }

        // 绘图区域：底部留出图例空间。
        const double legendHeight = 34.0;
        QRectF plot = canvas.adjusted(24, 20, -24, -legendHeight);
        if (plot.width() <= 10.0 || plot.height() <= 10.0)
            return;

        // 计算未变形与变形后的外包框。
        double minX = m_project.nodes.first().x;
        double maxX = minX;
        double minY = m_project.nodes.first().y;
        double maxY = minY;
        for (const Node& node : m_project.nodes)
        {
            minX = std::min(minX, node.x);
            maxX = std::max(maxX, node.x);
            minY = std::min(minY, node.y);
            maxY = std::max(maxY, node.y);
        }
        for (const DisplacedNode& node : m_nodes)
        {
            minX = std::min(minX, node.xDeformed);
            maxX = std::max(maxX, node.xDeformed);
            minY = std::min(minY, node.yDeformed);
            maxY = std::max(maxY, node.yDeformed);
        }

        double spanX = maxX - minX;
        double spanY = maxY - minY;
        if (spanX < 1e-9)
            spanX = 1.0;
        if (spanY < 1e-9)
            spanY = 1.0;

        const double paddingX = spanX * 0.08;
        const double paddingY = spanY * 0.08;
        QRectF bounds(minX - paddingX, minY - paddingY, spanX + 2 * paddingX, spanY + 2 * paddingY);

        const double factor = std::min(plot.width() / bounds.width(), plot.height() / bounds.height());

        // 按比例缩放后居中，避免模型贴在画布左下角。
        const double contentWidth = bounds.width() * factor;
        const double contentHeight = bounds.height() * factor;
        const QRectF drawRect(plot.left() + (plot.width() - contentWidth) / 2.0,
                              plot.top() + (plot.height() - contentHeight) / 2.0,
                              contentWidth, contentHeight);

        QHash<int, QPointF> screenNodes;
        screenNodes.reserve(m_nodes.size());
        for (const DisplacedNode& node : m_nodes)
        {
            screenNodes.insert(node.id, mapToScreen(QPointF(node.xDeformed, node.yDeformed), drawRect, bounds, factor));
        }

        // 未变形轮廓（灰色虚线）。
        if (m_showUndeformed)
        {
            painter.setPen(QPen(kUndeformedColor, 1.2, Qt::DashLine));
            for (const Element& element : m_project.elements)
            {
                const Node* node1 = nullptr;
                const Node* node2 = nullptr;
                for (const Node& node : m_project.nodes)
                {
                    if (node.id == element.node1) node1 = &node;
                    if (node.id == element.node2) node2 = &node;
                }
                if (node1 == nullptr || node2 == nullptr)
                    continue;
                painter.drawLine(mapToScreen(QPointF(node1->x, node1->y), drawRect, bounds, factor),
                                 mapToScreen(QPointF(node2->x, node2->y), drawRect, bounds, factor));
            }
        }

        // 变形轮廓（按轴力着色）。
        for (const Element& element : m_project.elements)
        {
            const auto it1 = screenNodes.constFind(element.node1);
            const auto it2 = screenNodes.constFind(element.node2);
            if (it1 == screenNodes.constEnd() || it2 == screenNodes.constEnd())
                continue;

            QColor color = kZeroColor;
            const auto resultIt = m_elementResults.constFind(element.id);
            if (resultIt != m_elementResults.constEnd())
            {
                const double force = resultIt.value().axialForce;
                if (force > kForceTolerance)
                    color = kTensionColor;
                else if (force < -kForceTolerance)
                    color = kCompressionColor;
            }

            painter.setPen(QPen(color, 2.6, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(it1.value(), it2.value());
        }

        // 节点与编号。
        painter.setBrush(QColor(255, 255, 255));
        for (const DisplacedNode& node : m_nodes)
        {
            const QPointF point = screenNodes.value(node.id);
            painter.setPen(QPen(kNodeColor, 1.2));
            painter.drawEllipse(point, 3.5, 3.5);

            if (m_showNodeIds)
            {
                // 节点编号加浅色底衬，避免与杆件线条重叠后看不清。
                const QFontMetrics metrics(painter.font());
                const QString label = QString::number(node.id);
                const QRectF textRect(point.x() + 5.0, point.y() - 18.0,
                                      metrics.horizontalAdvance(label) + 6.0,
                                      metrics.height());
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(255, 255, 255, 210));
                painter.drawRect(textRect);
                painter.setPen(QColor(70, 70, 70));
                painter.drawText(textRect, Qt::AlignCenter, label);
                painter.setBrush(QColor(255, 255, 255));
            }
        }

        // 图例与放大系数说明。
        const QRectF legendRect(canvas.left() + 24, canvas.bottom() - legendHeight + 6,
                                canvas.width() - 48, legendHeight - 10);
        painter.setPen(QColor(90, 90, 90));
        painter.drawLine(QPointF(legendRect.left(), legendRect.center().y()),
                         QPointF(legendRect.left() + 26, legendRect.center().y()));
        painter.setPen(kTensionColor);
        painter.drawLine(QPointF(legendRect.left(), legendRect.center().y()),
                         QPointF(legendRect.left() + 26, legendRect.center().y()));
        painter.setPen(QColor(90, 90, 90));
        painter.drawText(QPointF(legendRect.left() + 32, legendRect.center().y() + 4),
                         QStringLiteral("受拉"));

        const double secondX = legendRect.left() + 82;
        painter.setPen(kCompressionColor);
        painter.drawLine(QPointF(secondX, legendRect.center().y()),
                         QPointF(secondX + 26, legendRect.center().y()));
        painter.setPen(QColor(90, 90, 90));
        painter.drawText(QPointF(secondX + 32, legendRect.center().y() + 4), QStringLiteral("受压"));

        const double thirdX = legendRect.left() + 164;
        painter.setPen(QPen(kUndeformedColor, 1.2, Qt::DashLine));
        painter.drawLine(QPointF(thirdX, legendRect.center().y()),
                         QPointF(thirdX + 26, legendRect.center().y()));
        painter.setPen(QColor(90, 90, 90));
        painter.drawText(QPointF(thirdX + 32, legendRect.center().y() + 4), QStringLiteral("未变形"));

        const QString scaleText = QStringLiteral("变形放大系数 ×%1").arg(ResultAnalyzer::formatNumber(m_scale, 4));
        painter.drawText(legendRect, Qt::AlignRight | Qt::AlignVCenter, scaleText);

        if (!ResultAnalyzer::hasResults(m_project))
        {
            painter.setPen(QColor(150, 90, 30));
            painter.drawText(plot.adjusted(6, 6, -6, -6), Qt::AlignTop | Qt::AlignLeft,
                             QStringLiteral("当前无计算结果：图为未变形模型。"));
        }
    }
}
