#pragma once

#include <QGraphicsObject>
#include <QPointF>
#include <QString>

class ShapeItem : public QGraphicsObject
{
    Q_OBJECT

public:
    ShapeItem(int id, const QString &type, qreal width, qreal height);

    int id() const;
    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
               QWidget *widget = nullptr) override;

signals:
    void positionChanged(int id, const QPointF &position);

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;

private:
    int m_id;
    QString m_type;
    qreal m_width;
    qreal m_height;
};
