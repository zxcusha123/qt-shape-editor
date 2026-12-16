#include "shape_count_delegate.h"

#include <QApplication>
#include <QPainter>
#include <QPolygonF>

ShapeCountDelegate::ShapeCountDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

void ShapeCountDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                               const QModelIndex &index) const
{
    QStyleOptionViewItem backgroundOption(option);
    initStyleOption(&backgroundOption, index);
    backgroundOption.text.clear();
    const QStyle *style = backgroundOption.widget
        ? backgroundOption.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &backgroundOption, painter,
                       backgroundOption.widget);

    const int count = index.data(Qt::DisplayRole).toInt();
    const int iconCount = count <= 0 ? 0 : (count <= 3 ? 1 : (count <= 10 ? 2 : 3));
    const QString type = index.sibling(index.row(), 1).data(Qt::DisplayRole).toString();
    const qreal size = 14;
    const qreal gap = 4;
    const qreal x = option.rect.left() + 8;
    const qreal y = option.rect.center().y() - size / 2;
    painter->save();
    painter->setPen(QPen(option.palette.color(QPalette::Text), 1));
    painter->setBrush(option.palette.color(QPalette::Text));
    for (int i = 0; i < iconCount; ++i)
        drawShape(painter, QRectF(x + i * (size + gap), y, size, size), type);

    const qreal textX = x + iconCount * (size + gap) + 2;
    painter->setPen(option.palette.color(QPalette::Text));
    painter->drawText(QRectF(textX, option.rect.top(), option.rect.right() - textX - 4,
                             option.rect.height()),
                      Qt::AlignVCenter | Qt::AlignLeft, QString::number(count));
    painter->restore();
}

void ShapeCountDelegate::drawShape(QPainter *painter, const QRectF &rect, const QString &type)
{
    if (type == QStringLiteral("Эллипс")) {
        painter->drawEllipse(rect.adjusted(1, 2, -1, -2));
    } else if (type == QStringLiteral("Прямоугольник")) {
        painter->drawRect(rect.adjusted(1, 2, -1, -2));
    } else {
        QPolygonF polygon;
        polygon << QPointF(rect.center().x(), rect.top() + 1)
                << QPointF(rect.right() - 1, rect.center().y())
                << QPointF(rect.center().x(), rect.bottom() - 1)
                << QPointF(rect.left() + 1, rect.center().y());
        painter->drawPolygon(polygon);
    }
}
