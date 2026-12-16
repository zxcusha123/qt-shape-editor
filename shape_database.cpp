#include "shape_database.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
int nextConnectionId()
{
    static int id = 0;
    return ++id;
}

void setError(QString *error, const QString &message)
{
    if (error)
        *error = message;
}
}

ShapeDatabase::ShapeDatabase(const QString &databasePath)
    : m_connectionName(QStringLiteral("shape_editor_%1").arg(nextConnectionId())),
      m_database(QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName))
{
    m_database.setDatabaseName(databasePath);
}

ShapeDatabase::~ShapeDatabase()
{
    const QString connectionName = m_connectionName;
    m_database.close();
    m_database = QSqlDatabase();
    QSqlDatabase::removeDatabase(connectionName);
}

bool ShapeDatabase::initialize(QString *error)
{
    if (!m_database.open()) {
        setError(error, m_database.lastError().text());
        return false;
    }

    QSqlQuery query(m_database);
    const QStringList statements = {
        QStringLiteral("PRAGMA foreign_keys = ON"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS shapes ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "type TEXT NOT NULL CHECK(type IN ('Эллипс', 'Прямоугольник', 'Многоугольник')), "
            "width REAL NOT NULL CHECK(width > 0), "
            "height REAL NOT NULL CHECK(height > 0), "
            "x REAL NOT NULL, "
            "y REAL NOT NULL, "
            "type_count INTEGER NOT NULL DEFAULT 0 CHECK(type_count >= 0))"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS links ("
            "first_id INTEGER NOT NULL REFERENCES shapes(id) ON DELETE CASCADE, "
            "second_id INTEGER NOT NULL REFERENCES shapes(id) ON DELETE CASCADE, "
            "PRIMARY KEY(first_id, second_id), CHECK(first_id < second_id))"),
        QStringLiteral(
            "CREATE TRIGGER IF NOT EXISTS shapes_count_after_insert "
            "AFTER INSERT ON shapes BEGIN "
            "UPDATE shapes SET type_count = "
            "(SELECT COUNT(*) FROM shapes WHERE type = NEW.type) "
            "WHERE type = NEW.type; END"),
        QStringLiteral(
            "CREATE TRIGGER IF NOT EXISTS shapes_count_after_delete "
            "AFTER DELETE ON shapes BEGIN "
            "UPDATE shapes SET type_count = "
            "(SELECT COUNT(*) FROM shapes WHERE type = OLD.type) "
            "WHERE type = OLD.type; END")
    };

    for (const QString &statement : statements) {
        if (!query.exec(statement)) {
            setError(error, query.lastError().text());
            return false;
        }
    }
    return true;
}

bool ShapeDatabase::addShape(const QString &type, qreal width, qreal height,
                             const QPointF &position, int *id, QString *error)
{
    QSqlQuery query(m_database);
    query.prepare(QStringLiteral(
        "INSERT INTO shapes(type, width, height, x, y) VALUES(?, ?, ?, ?, ?)"));
    query.addBindValue(type);
    query.addBindValue(width);
    query.addBindValue(height);
    query.addBindValue(position.x());
    query.addBindValue(position.y());
    if (!query.exec()) {
        setError(error, query.lastError().text());
        return false;
    }
    if (id)
        *id = query.lastInsertId().toInt();
    return true;
}

bool ShapeDatabase::addLink(int firstId, int secondId, QString *error)
{
    if (firstId == secondId) {
        setError(error, QStringLiteral("Нельзя связать фигуру саму с собой."));
        return false;
    }
    if (firstId > secondId)
        qSwap(firstId, secondId);

    QSqlQuery query(m_database);
    query.prepare(QStringLiteral("INSERT OR IGNORE INTO links(first_id, second_id) VALUES(?, ?)"));
    query.addBindValue(firstId);
    query.addBindValue(secondId);
    if (!query.exec()) {
        setError(error, query.lastError().text());
        return false;
    }
    if (query.numRowsAffected() == 0) {
        setError(error, QStringLiteral("Такая связь уже существует."));
        return false;
    }
    return true;
}

bool ShapeDatabase::deleteShape(int id, QString *error)
{
    QSqlQuery query(m_database);
    query.prepare(QStringLiteral("DELETE FROM shapes WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        setError(error, query.lastError().text());
        return false;
    }
    if (query.numRowsAffected() == 0) {
        setError(error, QStringLiteral("Фигура не найдена."));
        return false;
    }
    return true;
}

bool ShapeDatabase::updatePosition(int id, const QPointF &position, QString *error)
{
    QSqlQuery query(m_database);
    query.prepare(QStringLiteral("UPDATE shapes SET x = ?, y = ? WHERE id = ?"));
    query.addBindValue(position.x());
    query.addBindValue(position.y());
    query.addBindValue(id);
    if (!query.exec()) {
        setError(error, query.lastError().text());
        return false;
    }
    return true;
}

QVector<ShapeRecord> ShapeDatabase::shapes(QString *error) const
{
    QVector<ShapeRecord> result;
    QSqlQuery query(m_database);
    if (!query.exec(QStringLiteral(
            "SELECT id, type, width, height, x, y, type_count FROM shapes ORDER BY id"))) {
        setError(error, query.lastError().text());
        return result;
    }
    while (query.next()) {
        ShapeRecord shape;
        shape.id = query.value(0).toInt();
        shape.type = query.value(1).toString();
        shape.width = query.value(2).toDouble();
        shape.height = query.value(3).toDouble();
        shape.position = QPointF(query.value(4).toDouble(), query.value(5).toDouble());
        shape.typeCount = query.value(6).toInt();
        result.append(shape);
    }
    return result;
}

QVector<ShapeLink> ShapeDatabase::links(QString *error) const
{
    QVector<ShapeLink> result;
    QSqlQuery query(m_database);
    if (!query.exec(QStringLiteral("SELECT first_id, second_id FROM links ORDER BY first_id, second_id"))) {
        setError(error, query.lastError().text());
        return result;
    }
    while (query.next()) {
        ShapeLink link;
        link.firstId = query.value(0).toInt();
        link.secondId = query.value(1).toInt();
        result.append(link);
    }
    return result;
}

QSqlDatabase ShapeDatabase::connection() const
{
    return m_database;
}
