#pragma once

#include "shape_database.h"

#include <QMainWindow>

class QComboBox;
class QGraphicsView;
class QLabel;
class QSqlTableModel;
class QSpinBox;
class QTableView;
class ShapeGraphicsScene;

class ShapeEditor : public QMainWindow
{
    Q_OBJECT

public:
    explicit ShapeEditor(ShapeDatabase *database, QWidget *parent = nullptr);

private slots:
    void addShape();
    void startLink();
    void handleShapeClick(int id);
    void deleteSelectedShape();
    void applyFilters();
    void refreshGraph();

private:
    void showDatabaseError(const QString &message);
    int selectedShapeId() const;

    ShapeDatabase *m_database;
    QSqlTableModel *m_model;
    ShapeGraphicsScene *m_scene;
    QGraphicsView *m_graphicsView;
    QTableView *m_tableView;
    QComboBox *m_shapeType;
    QSpinBox *m_width;
    QSpinBox *m_height;
    QComboBox *m_typeFilter;
    QSpinBox *m_idFilter;
    QSpinBox *m_countFilter;
    QLabel *m_linkStatus;
    int m_pendingLinkId = -1;
};
