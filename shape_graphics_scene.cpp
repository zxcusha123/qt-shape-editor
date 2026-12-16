#include "shape_graphics_scene.h"

#include "shape_item.h"

#include <QGraphicsLineItem>
#include <QGraphicsSceneMouseEvent>
#include <QPen>

ShapeGraphicsScene::ShapeGraphicsScene(QObject *parent)
    : QGraphicsScene(parent)
{
    setSceneRect(0, 0, 900, 600);
}

void ShapeGraphicsScene::setGraph(const QVector<ShapeRecord> &shapes,
                                  const QVector<ShapeLink> &links)
{
    clear();
    m_items.clear();
    m_lines.clear();
    m_links = links;

    for (const ShapeRecord &shape : shapes) {
        auto *item = new ShapeItem(shape.id, shape.type, shape.width, shape.height);
        addItem(item);
        item->setPos(shape.position);
        m_items.insert(shape.id, item);
        connect(item, &ShapeItem::positionChanged, this, [this](int id, const QPointF &position) {
            updateIncidentLines(id);
            emit itemMoved(id, position);
        });
    }

    for (const ShapeLink &link : m_links) {
        ShapeItem *first = m_items.value(link.firstId, nullptr);
        ShapeItem *second = m_items.value(link.secondId, nullptr);
        if (!first || !second)
            continue;
        auto *line = addLine(QLineF(first->scenePos(), second->scenePos()),
                             QPen(QColor(90, 105, 125), 2));
        line->setZValue(-1);
        m_lines.append(line);
    }
}

void ShapeGraphicsScene::setLinkMode(bool enabled)
{
    m_linkMode = enabled;
}

void ShapeGraphicsScene::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    if (m_linkMode && event->button() == Qt::LeftButton) {
        QGraphicsItem *item = itemAt(event->scenePos(), QTransform());
        auto *shape = dynamic_cast<ShapeItem *>(item);
        if (shape) {
            emit shapeClicked(shape->id());
            event->accept();
            return;
        }
    }
    QGraphicsScene::mousePressEvent(event);
}

void ShapeGraphicsScene::updateIncidentLines(int id)
{
    for (int i = 0; i < m_links.size(); ++i) {
        const ShapeLink &link = m_links.at(i);
        if (link.firstId != id && link.secondId != id)
            continue;
        ShapeItem *first = m_items.value(link.firstId, nullptr);
        ShapeItem *second = m_items.value(link.secondId, nullptr);
        if (first && second && i < m_lines.size())
            m_lines.at(i)->setLine(QLineF(first->scenePos(), second->scenePos()));
    }
}
