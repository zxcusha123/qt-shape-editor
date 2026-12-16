#pragma once

#include <QPointF>
#include <QSqlDatabase>
#include <QString>
#include <QVariant>
#include <QVector>

struct ShapeRecord
{
    int id = 0;
    QString type;
    qreal width = 0;
    qreal height = 0;
    QPointF position;
    int typeCount = 0;
};

struct ShapeLink
{
    int firstId = 0;
    int secondId = 0;
};

class ShapeDatabase
{
public:
    explicit ShapeDatabase(const QString &databasePath);
    ~ShapeDatabase();

    ShapeDatabase(const ShapeDatabase &) = delete;
    ShapeDatabase &operator=(const ShapeDatabase &) = delete;

    bool initialize(QString *error = nullptr);
    bool addShape(const QString &type, qreal width, qreal height,
                  const QPointF &position, int *id = nullptr,
                  QString *error = nullptr);
    bool addLink(int firstId, int secondId, QString *error = nullptr);
    bool deleteShape(int id, QString *error = nullptr);
    bool updatePosition(int id, const QPointF &position, QString *error = nullptr);
    QVector<ShapeRecord> shapes(QString *error = nullptr) const;
    QVector<ShapeLink> links(QString *error = nullptr) const;

    QSqlDatabase connection() const;

private:
    QString m_connectionName;
    QSqlDatabase m_database;
};
