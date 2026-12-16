#include "shape_editor.h"

#include "shape_count_delegate.h"
#include "shape_graphics_scene.h"
#include "shape_item.h"

#include <QComboBox>
#include <QFormLayout>
#include <QGraphicsView>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QSqlError>
#include <QSqlTableModel>
#include <QSplitter>
#include <QStatusBar>
#include <QTableView>
#include <QVBoxLayout>
#include <QWidget>

namespace {
const QStringList shapeTypes = {
    QStringLiteral("Эллипс"),
    QStringLiteral("Прямоугольник"),
    QStringLiteral("Многоугольник")
};
}

ShapeEditor::ShapeEditor(ShapeDatabase *database, QWidget *parent)
    : QMainWindow(parent),
      m_database(database),
      m_model(new QSqlTableModel(this, database->connection())),
      m_scene(new ShapeGraphicsScene(this)),
      m_graphicsView(new QGraphicsView(m_scene)),
      m_tableView(new QTableView),
      m_shapeType(new QComboBox),
      m_width(new QSpinBox),
      m_height(new QSpinBox),
      m_typeFilter(new QComboBox),
      m_idFilter(new QSpinBox),
      m_countFilter(new QSpinBox),
      m_linkStatus(new QLabel(QStringLiteral("Связь не выбрана")))
{
    setWindowTitle(QStringLiteral("Редактор фигур — Qt и SQLite"));
    resize(1200, 760);

    auto *central = new QWidget;
    auto *mainLayout = new QVBoxLayout(central);
    auto *toolbarLayout = new QHBoxLayout;
    auto *createGroup = new QGroupBox(QStringLiteral("Новая фигура"));
    auto *createLayout = new QFormLayout(createGroup);
    m_shapeType->addItems(shapeTypes);
    m_width->setRange(20, 250);
    m_width->setValue(100);
    m_height->setRange(20, 250);
    m_height->setValue(70);
    createLayout->addRow(QStringLiteral("Форма:"), m_shapeType);
    createLayout->addRow(QStringLiteral("Ширина:"), m_width);
    createLayout->addRow(QStringLiteral("Высота:"), m_height);
    auto *addButton = new QPushButton(QStringLiteral("Добавить фигуру"));
    createLayout->addRow(addButton);
    toolbarLayout->addWidget(createGroup);

    auto *linkGroup = new QGroupBox(QStringLiteral("Связи"));
    auto *linkLayout = new QVBoxLayout(linkGroup);
    auto *linkButton = new QPushButton(QStringLiteral("Создать связь"));
    linkLayout->addWidget(linkButton);
    linkLayout->addWidget(m_linkStatus);
    linkLayout->addStretch();
    toolbarLayout->addWidget(linkGroup);
    toolbarLayout->addStretch();
    mainLayout->addLayout(toolbarLayout);

    m_idFilter->setRange(0, 1000000000);
    m_idFilter->setSpecialValueText(QStringLiteral("Все"));
    m_countFilter->setRange(0, 1000000000);
    m_countFilter->setSpecialValueText(QStringLiteral("Любое"));
    m_typeFilter->addItem(QStringLiteral("Все типы"));
    m_typeFilter->addItems(shapeTypes);
    auto *filterLayout = new QHBoxLayout;
    filterLayout->addWidget(new QLabel(QStringLiteral("Номер фигуры:")));
    filterLayout->addWidget(m_idFilter);
    filterLayout->addWidget(new QLabel(QStringLiteral("Тип:")));
    filterLayout->addWidget(m_typeFilter);
    filterLayout->addWidget(new QLabel(QStringLiteral("Фигур этого типа:")));
    filterLayout->addWidget(m_countFilter);
    auto *filterButton = new QPushButton(QStringLiteral("Применить фильтр"));
    auto *clearFilterButton = new QPushButton(QStringLiteral("Сбросить"));
    auto *deleteButton = new QPushButton(QStringLiteral("Удалить выбранную фигуру"));
    filterLayout->addWidget(filterButton);
    filterLayout->addWidget(clearFilterButton);
    filterLayout->addWidget(deleteButton);
    mainLayout->addLayout(filterLayout);

    auto *splitter = new QSplitter(Qt::Horizontal);
    m_graphicsView->setRenderHint(QPainter::Antialiasing);
    m_graphicsView->setDragMode(QGraphicsView::RubberBandDrag);
    m_graphicsView->setMinimumSize(450, 400);
    splitter->addWidget(m_graphicsView);

    m_model->setTable(QStringLiteral("shapes"));
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    if (!m_model->select())
        showDatabaseError(m_model->lastError().text());
    m_tableView->setModel(m_model);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->setItemDelegateForColumn(6, new ShapeCountDelegate(m_tableView));
    m_tableView->setColumnHidden(2, true);
    m_tableView->setColumnHidden(3, true);
    m_tableView->setColumnHidden(4, true);
    m_tableView->setColumnHidden(5, true);
    m_tableView->setColumnWidth(0, 65);
    m_tableView->setColumnWidth(1, 150);
    m_tableView->setColumnWidth(6, 175);
    const QStringList headers = {
        QStringLiteral("Номер"), QStringLiteral("Тип"), QStringLiteral("Ширина"),
        QStringLiteral("Высота"), QStringLiteral("X"), QStringLiteral("Y"),
        QStringLiteral("Фигур этого типа")
    };
    for (int column = 0; column < headers.size(); ++column)
        m_model->setHeaderData(column, Qt::Horizontal, headers.at(column));
    splitter->addWidget(m_tableView);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    mainLayout->addWidget(splitter, 1);
    setCentralWidget(central);

    connect(addButton, &QPushButton::clicked, this, &ShapeEditor::addShape);
    connect(linkButton, &QPushButton::clicked, this, &ShapeEditor::startLink);
    connect(filterButton, &QPushButton::clicked, this, &ShapeEditor::applyFilters);
    connect(clearFilterButton, &QPushButton::clicked, this, [this]() {
        m_idFilter->setValue(0);
        m_countFilter->setValue(0);
        m_typeFilter->setCurrentIndex(0);
        applyFilters();
    });
    connect(deleteButton, &QPushButton::clicked, this, &ShapeEditor::deleteSelectedShape);
    connect(m_scene, &ShapeGraphicsScene::shapeClicked, this, &ShapeEditor::handleShapeClick);
    connect(m_scene, &ShapeGraphicsScene::itemMoved, this, [this](int id, const QPointF &position) {
        QString error;
        if (!m_database->updatePosition(id, position, &error))
            showDatabaseError(error);
    });
    connect(m_tableView->selectionModel(), &QItemSelectionModel::currentRowChanged,
            this, [this](const QModelIndex &current) {
        if (current.isValid()) {
            const int id = m_model->index(current.row(), 0).data().toInt();
            for (QGraphicsItem *item : m_scene->items()) {
                if (auto *shape = dynamic_cast<ShapeItem *>(item))
                    shape->setSelected(shape->id() == id);
            }
        }
    });
    refreshGraph();
}

void ShapeEditor::addShape()
{
    const int count = m_model->rowCount();
    const QPointF position(70 + (count % 6) * 140, 70 + (count / 6) * 120);
    QString error;
    if (!m_database->addShape(m_shapeType->currentText(), m_width->value(),
                              m_height->value(), position, nullptr, &error)) {
        showDatabaseError(error);
        return;
    }
    if (!m_model->select()) {
        showDatabaseError(m_model->lastError().text());
        return;
    }
    refreshGraph();
}

void ShapeEditor::startLink()
{
    m_pendingLinkId = -1;
    m_scene->setLinkMode(true);
    m_linkStatus->setText(QStringLiteral("Нажмите на первую фигуру"));
    statusBar()->showMessage(QStringLiteral("Выберите на сцене две фигуры для связи."));
}

void ShapeEditor::handleShapeClick(int id)
{
    if (m_pendingLinkId < 0) {
        m_pendingLinkId = id;
        m_linkStatus->setText(QStringLiteral("Фигура %1 выбрана — нажмите вторую")
                                  .arg(id));
        return;
    }

    QString error;
    if (!m_database->addLink(m_pendingLinkId, id, &error)) {
        m_linkStatus->setText(error);
        statusBar()->showMessage(error, 5000);
    } else {
        m_linkStatus->setText(QStringLiteral("Связь %1 — %2 добавлена")
                                  .arg(m_pendingLinkId).arg(id));
        refreshGraph();
    }
    m_pendingLinkId = -1;
    m_scene->setLinkMode(false);
}

void ShapeEditor::deleteSelectedShape()
{
    const int id = selectedShapeId();
    if (id < 0) {
        statusBar()->showMessage(QStringLiteral("Сначала выберите фигуру в таблице."), 4000);
        return;
    }
    const QMessageBox::StandardButton answer = QMessageBox::question(
        this, QStringLiteral("Удаление фигуры"),
        QStringLiteral("Удалить фигуру %1 и все связанные с ней линии?").arg(id),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QString error;
    if (!m_database->deleteShape(id, &error)) {
        showDatabaseError(error);
        return;
    }
    if (!m_model->select()) {
        showDatabaseError(m_model->lastError().text());
        return;
    }
    refreshGraph();
}

void ShapeEditor::applyFilters()
{
    QStringList conditions;
    if (m_idFilter->value() > 0)
        conditions.append(QStringLiteral("id = %1").arg(m_idFilter->value()));
    if (m_typeFilter->currentIndex() > 0) {
        const QString type = m_typeFilter->currentText();
        conditions.append(QStringLiteral("type = '%1'").arg(
            QString(type).replace(QLatin1Char('\''), QStringLiteral("''"))));
    }
    if (m_countFilter->value() > 0)
        conditions.append(QStringLiteral("type_count = %1").arg(m_countFilter->value()));

    m_model->setFilter(conditions.join(QStringLiteral(" AND ")));
    if (!m_model->select())
        showDatabaseError(m_model->lastError().text());
}

void ShapeEditor::refreshGraph()
{
    QString error;
    const QVector<ShapeRecord> shapes = m_database->shapes(&error);
    if (!error.isEmpty()) {
        showDatabaseError(error);
        return;
    }
    const QVector<ShapeLink> links = m_database->links(&error);
    if (!error.isEmpty()) {
        showDatabaseError(error);
        return;
    }
    m_scene->setGraph(shapes, links);
    const qreal width = qMax<qreal>(900, 200 + shapes.size() * 20);
    const qreal height = qMax<qreal>(600, 150 + shapes.size() * 30);
    m_scene->setSceneRect(0, 0, width, height);
}

void ShapeEditor::showDatabaseError(const QString &message)
{
    QMessageBox::critical(this, QStringLiteral("Ошибка базы данных"), message);
}

int ShapeEditor::selectedShapeId() const
{
    const QModelIndexList rows = m_tableView->selectionModel()->selectedRows();
    if (rows.isEmpty())
        return -1;
    return m_model->index(rows.first().row(), 0).data().toInt();
}
