#include "shape_database.h"
#include "shape_editor.h"

#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("QtLab"));
    QCoreApplication::setApplicationName(QStringLiteral("ShapeEditor"));

    const QString dataDirectory = QStandardPaths::writableLocation(
        QStandardPaths::AppDataLocation);
    if (!QDir().mkpath(dataDirectory)) {
        QMessageBox::critical(nullptr, QStringLiteral("Ошибка"),
                              QStringLiteral("Не удалось создать каталог данных: %1")
                                  .arg(dataDirectory));
        return 1;
    }

    ShapeDatabase database(dataDirectory + QStringLiteral("/shapes.sqlite"));
    QString error;
    if (!database.initialize(&error)) {
        QMessageBox::critical(nullptr, QStringLiteral("Ошибка базы данных"), error);
        return 1;
    }

    ShapeEditor editor(&database);
    editor.show();
    return app.exec();
}
