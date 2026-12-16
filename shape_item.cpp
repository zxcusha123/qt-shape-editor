#include "shape_item.h"

#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QStyleOptionGraphicsItem>

ShapeItem::ShapeItem(int id, const QString &type, qreal width, qreal height)
    : m_id(id), m_type(type), m_width(width), m_height(height)
{
    setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
    setZValue(1);
}

int ShapeItem::id() const
{
    return m_id;
}

QRectF ShapeItem::boundingRect() const
{
    return QRectF(-m_width / 2.0 - 2, -m_height / 2.0 - 2, m_width + 4, m_height + 4);
}

void ShapeItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *)
{
    const bool selected = option->state & QStyle::State_Selected;
    painter->setPen(QPen(selected ? QColor(20, 95, 190) : QColor(45, 70, 105),
                         selected ? 3 : 2));
    painter->setBrush(selected ? QColor(190, 220, 255) : QColor(220, 235, 250));
    const QRectF rect(-m_width / 2.0, -m_height / 2.0, m_width, m_height);
    if (m_type == QStringLiteral("Эллипс")) {
        painter->drawEllipse(rect);
    } else if (m_type == QStringLiteral("Прямоугольник")) {
        painter->drawRect(rect);
    } else {
        QPolygonF polygon;
        polygon << QPointF(0, -m_height / 2.0)
                << QPointF(m_width / 2.0, -m_height / 4.0)
                << QPointF(m_width / 2.0, m_height / 4.0)
                << QPointF(0, m_height / 2.0)
                << QPointF(-m_width / 2.0, m_height / 4.0)
                << QPointF(-m_width / 2.0, -m_height / 4.0);
        painter->drawPolygon(polygon);
    }
}

QVariant ShapeItem::itemChange(GraphicsItemChange change, const QVariant &value)
{
    if (change == ItemPositionHasChanged)
        emit positionChanged(m_id, pos());
    return QGraphicsItem::itemChange(change, value);
}
