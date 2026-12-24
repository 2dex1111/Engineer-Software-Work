#pragma once

#include "Common/TASDataTypes.h"

#include <QGraphicsView>
#include <QHash>
#include <QList>
#include <QRectF>
#include <QStringList>
#include <QVector>

class QGraphicsEllipseItem;
class QGraphicsItem;
class QGraphicsLineItem;
class QGraphicsScene;
class QShowEvent;
class QWheelEvent;

namespace TAS
{
    class TrussModelView : public QGraphicsView
    {
        Q_OBJECT
    public:
        enum ItemKind
        {
            NoKind = 0,
            NodeKind = 1,
            ElementKind = 2
        };
        enum ItemDataRole
        {
            KindRole = Qt::UserRole + 1,
            IdRole = Qt::UserRole + 2
        };

        explicit TrussModelView(QWidget* parent = nullptr);

        void setModelData(const QVector<Node>& nodes, const QVector<Element>& elements);
        void clearModelData();
        void fitModel();
        void zoomIn();
        void zoomOut();
        void setLabelsVisible(bool visible);
        void selectNode(int id);
        void selectElement(int id);

        bool hasVisualModel() const;
        int visualNodeCount() const { return m_nodeItems.size(); }
        int visualElementCount() const { return m_elementItems.size(); }
        QStringList visibleLabelTexts() const;
        QStringList modelLabelTexts() const;

    signals:
        void nodeSelected(int id);
        void elementSelected(int id);
        void selectionCleared();

    protected:
        void drawBackground(QPainter* painter, const QRectF& rect) override;
        void drawForeground(QPainter* painter, const QRectF& rect) override;
        void wheelEvent(QWheelEvent* event) override;
        void showEvent(QShowEvent* event) override;

    private slots:
        void handleSceneSelectionChanged();

    private:
        void updateSelectionAppearance();
        void zoomBy(double factor);

        QGraphicsScene* m_scene = nullptr;
        QHash<int, QGraphicsEllipseItem*> m_nodeItems;
        QHash<int, QGraphicsLineItem*> m_elementItems;
        QList<QGraphicsItem*> m_labelItems;
        QRectF m_fitRect;
        bool m_updatingSelection = false;
        bool m_labelsVisible = true;
        bool m_needInitialFit = false;
    };
}
