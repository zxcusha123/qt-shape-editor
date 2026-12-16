#include "shape_database.h"

#include <QSqlError>
#include <QSqlTableModel>
#include <QtTest>

class ShapeDatabaseTests : public QObject
{
    Q_OBJECT

private slots:
    void countsAndCascadeDelete();
    void rejectsSelfLinksAndPreservesPositions();
    void filtersModelWithoutDeletingRows();
};

void ShapeDatabaseTests::countsAndCascadeDelete()
{
    ShapeDatabase database(QStringLiteral(":memory:"));
    QString error;
    QVERIFY2(database.initialize(&error), qPrintable(error));

    int firstId = 0;
    int secondId = 0;
    QVERIFY2(database.addShape(QStringLiteral("Эллипс"), 80, 60, QPointF(10, 20),
                               &firstId, &error), qPrintable(error));
    QVERIFY2(database.addShape(QStringLiteral("Эллипс"), 90, 50, QPointF(30, 40),
                               &secondId, &error), qPrintable(error));
    QVERIFY2(database.addLink(firstId, secondId, &error), qPrintable(error));

    QVector<ShapeRecord> shapes = database.shapes(&error);
    QCOMPARE(shapes.size(), 2);
    QCOMPARE(shapes.at(0).typeCount, 2);
    QCOMPARE(shapes.at(1).typeCount, 2);
    QCOMPARE(database.links(&error).size(), 1);

    QVERIFY2(database.deleteShape(firstId, &error), qPrintable(error));
    shapes = database.shapes(&error);
    QCOMPARE(shapes.size(), 1);
    QCOMPARE(shapes.first().id, secondId);
    QCOMPARE(shapes.first().typeCount, 1);
    QVERIFY(database.links(&error).isEmpty());
}

void ShapeDatabaseTests::rejectsSelfLinksAndPreservesPositions()
{
    ShapeDatabase database(QStringLiteral(":memory:"));
    QString error;
    QVERIFY2(database.initialize(&error), qPrintable(error));

    int id = 0;
    const QPointF position(123.5, 76.25);
    QVERIFY2(database.addShape(QStringLiteral("Прямоугольник"), 120, 45,
                               position, &id, &error), qPrintable(error));
    QVERIFY(!database.addLink(id, id, &error));
    QVERIFY(!error.isEmpty());

    const QVector<ShapeRecord> shapes = database.shapes(&error);
    QCOMPARE(shapes.size(), 1);
    QCOMPARE(shapes.first().position, position);
    QCOMPARE(shapes.first().type, QStringLiteral("Прямоугольник"));

    QVERIFY2(database.updatePosition(id, QPointF(200, 150), &error), qPrintable(error));
    QCOMPARE(database.shapes(&error).first().position, QPointF(200, 150));
}

void ShapeDatabaseTests::filtersModelWithoutDeletingRows()
{
    ShapeDatabase database(QStringLiteral(":memory:"));
    QString error;
    QVERIFY2(database.initialize(&error), qPrintable(error));
    QVERIFY2(database.addShape(QStringLiteral("Эллипс"), 80, 60, QPointF(), nullptr, &error),
             qPrintable(error));
    QVERIFY2(database.addShape(QStringLiteral("Эллипс"), 80, 60, QPointF(), nullptr, &error),
             qPrintable(error));
    QVERIFY2(database.addShape(QStringLiteral("Прямоугольник"), 80, 60, QPointF(),
                               nullptr, &error), qPrintable(error));

    QSqlTableModel model(nullptr, database.connection());
    model.setTable(QStringLiteral("shapes"));
    QVERIFY2(model.select(), qPrintable(model.lastError().text()));
    QCOMPARE(model.rowCount(), 3);

    model.setFilter(QStringLiteral("type = 'Эллипс' AND type_count = 2"));
    QVERIFY2(model.select(), qPrintable(model.lastError().text()));
    QCOMPARE(model.rowCount(), 2);

    model.setFilter(QStringLiteral("type = 'Прямоугольник' AND type_count = 1"));
    QVERIFY2(model.select(), qPrintable(model.lastError().text()));
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(database.shapes(&error).size(), 3);
}

QTEST_GUILESS_MAIN(ShapeDatabaseTests)
#include "shape_database_tests.moc"
