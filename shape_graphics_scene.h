#pragma once

#include "shape_database.h"

#include <QGraphicsScene>
#include <QHash>
#include <QLineF>
#include <QVector>

class QGraphicsLineItem;
class ShapeItem;

class ShapeGraphicsScene : public QGraphicsScene
{
    Q_OBJECT

public:
    explicit ShapeGraphicsScene(QObject *parent = nullptr);
    void setGraph(const QVector<ShapeRecord> &shapes, const QVector<ShapeLink> &links);
    void setLinkMode(bool enabled);

signals:
    void shapeClicked(int id);
    void itemMoved(int id, const QPointF &position);

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;

private:
    void updateIncidentLines(int id);

    QHash<int, ShapeItem *> m_items;
    QVector<ShapeLink> m_links;
    QVector<QGraphicsLineItem *> m_lines;
    bool m_linkMode = false;
};
