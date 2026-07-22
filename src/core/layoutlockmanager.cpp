#include "layoutlockmanager.h"

#include <QMessageBox>

#include "document.h"
#include "group.h"
#include "table.h"
#include "tablemodel.h"

LayoutLockManager::LayoutLockManager(Document *document, QObject *parent)
    : QObject(parent)
    , m_document(document)
{
}

LayoutLockManager::~LayoutLockManager()
{
    m_connected.clear();
    m_connectedGroups.clear();
}

bool LayoutLockManager::isLocked() const
{
    return m_locked;
}

void LayoutLockManager::setLocked(bool locked)
{
    if (m_locked == locked)
        return;

    if (locked && !unifyGeometries())
        return;

    m_locked = locked;

    if (locked)
        connectAll();
    else
        disconnectAll();

    emit lockedChanged(m_locked);
}

bool LayoutLockManager::unifyGeometries()
{
    int maxRow = 0;
    int maxCol = 0;
    int minRow = -1;
    int minCol = -1;
    int tableCount = 0;

    for (int gi = 0; gi < m_document->groupCount(); ++gi) {
        Group *g = m_document->group(gi);
        for (int ti = 0; ti < g->tableCount(); ++ti) {
            TableModel *m = g->table(ti)->model();
            int r = m->rowCount();
            int c = m->columnCount();

            if (tableCount == 0) {
                minRow = maxRow = r;
                minCol = maxCol = c;
            } else {
                minRow = qMin(minRow, r);
                minCol = qMin(minCol, c);
                maxRow = qMax(maxRow, r);
                maxCol = qMax(maxCol, c);
            }
            ++tableCount;
        }
    }

    if (tableCount < 2) {
        m_lockedRow = maxRow;
        m_lockedCol = maxCol;
        return true;
    }

    if (maxRow == minRow && maxCol == minCol) {
        m_lockedRow = maxRow;
        m_lockedCol = maxCol;
        return true;
    }

    QString msg = tr("Locking layouts requires all tables to have identical "
                     "geometry, but the current tables range from %1\u00D7%2 "
                     "to %3\u00D7%4.\n\n"
                     "Expand all tables to %5\u00D7%6?")
                      .arg(minRow).arg(minCol)
                      .arg(maxRow).arg(maxCol)
                      .arg(maxRow).arg(maxCol);

    auto result = QMessageBox::question(
        nullptr, tr("Layout Mismatch"), msg,
        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);

    if (result != QMessageBox::Yes)
        return false;

    for (int gi = 0; gi < m_document->groupCount(); ++gi) {
        Group *g = m_document->group(gi);
        for (int ti = 0; ti < g->tableCount(); ++ti)
            g->table(ti)->model()->setDimensions(maxRow, maxCol);
    }

    m_lockedRow = maxRow;
    m_lockedCol = maxCol;
    return true;
}

QList<TableModel *> LayoutLockManager::allModels() const
{
    QList<TableModel *> models;
    for (int gi = 0; gi < m_document->groupCount(); ++gi) {
        Group *g = m_document->group(gi);
        for (int ti = 0; ti < g->tableCount(); ++ti)
            models.append(g->table(ti)->model());
    }
    return models;
}

void LayoutLockManager::connectAll()
{
    disconnectAll();

    for (TableModel *m : allModels())
        addModel(m);

    connect(m_document, &Document::groupInserted,
            this, &LayoutLockManager::onGroupInserted);
    connect(m_document, &Document::groupAboutToBeRemoved,
            this, &LayoutLockManager::onGroupAboutToBeRemoved);

    for (int gi = 0; gi < m_document->groupCount(); ++gi) {
        Group *g = m_document->group(gi);
        if (g)
            watchGroup(g);
    }
}

void LayoutLockManager::disconnectAll()
{
    for (TableModel *m : m_connected)
        disconnect(m, nullptr, this, nullptr);
    m_connected.clear();

    for (Group *g : m_connectedGroups)
        disconnect(g, nullptr, this, nullptr);
    m_connectedGroups.clear();

    disconnect(m_document, &Document::groupInserted,
               this, &LayoutLockManager::onGroupInserted);
    disconnect(m_document, &Document::groupAboutToBeRemoved,
               this, &LayoutLockManager::onGroupAboutToBeRemoved);
}

void LayoutLockManager::addModel(TableModel *model)
{
    if (m_connected.contains(model))
        return;

    if (m_lockedRow > 0 && m_lockedCol > 0)
        model->setDimensions(m_lockedRow, m_lockedCol);

    connect(model, &TableModel::rowInserted,
            this, &LayoutLockManager::onRowInserted);
    connect(model, &TableModel::columnInserted,
            this, &LayoutLockManager::onColumnInserted);
    connect(model, &TableModel::rowAboutToBeRemoved,
            this, &LayoutLockManager::onRowAboutToBeRemoved);
    connect(model, &TableModel::columnAboutToBeRemoved,
            this, &LayoutLockManager::onColumnAboutToBeRemoved);

    m_connected.insert(model);
}

void LayoutLockManager::watchGroup(Group *group)
{
    if (!group || m_connectedGroups.contains(group))
        return;

    m_connectedGroups.insert(group);
    connect(group, &Group::tableAdded, this,
            [this, group](int index) { onTableAdded(group, index); });
    connect(group, &Group::tableAboutToBeRemoved, this,
            [this, group](int index) { onTableAboutToBeRemoved(group, index); });
}

void LayoutLockManager::onGroupInserted(int index)
{
    Group *g = m_document->group(index);
    if (!g)
        return;

    for (int ti = 0; ti < g->tableCount(); ++ti) {
        Table *t = g->table(ti);
        if (t)
            addModel(t->model());
    }

    watchGroup(g);
}

void LayoutLockManager::onTableAdded(Group *group, int index)
{
    Table *t = group->table(index);
    if (!t)
        return;

    TableModel *model = t->model();

    if (m_connected.isEmpty() && m_lockedRow == 0 && m_lockedCol == 0) {
        m_lockedRow = model->rowCount();
        m_lockedCol = model->columnCount();
    }

    addModel(model);
}

void LayoutLockManager::removeModel(TableModel *model)
{
    if (!m_connected.contains(model))
        return;
    disconnect(model, nullptr, this, nullptr);
    m_connected.remove(model);
}

void LayoutLockManager::onTableAboutToBeRemoved(Group *group, int index)
{
    Q_UNUSED(group);
    Q_UNUSED(index);
    Table *t = group->table(index);
    if (t)
        removeModel(t->model());
}

void LayoutLockManager::onGroupAboutToBeRemoved(int index)
{
    Group *g = m_document->group(index);
    if (!g)
        return;

    for (int ti = 0; ti < g->tableCount(); ++ti) {
        Table *t = g->table(ti);
        if (t)
            removeModel(t->model());
    }
}

void LayoutLockManager::onRowInserted(int row)
{
    if (m_sync)
        return;
    SyncGuard guard(m_sync);

    TableModel *source = qobject_cast<TableModel *>(sender());
    for (TableModel *m : m_connected) {
        if (m != source)
            m->insertRow(row);
    }
}

void LayoutLockManager::onColumnInserted(int col)
{
    if (m_sync)
        return;
    SyncGuard guard(m_sync);

    TableModel *source = qobject_cast<TableModel *>(sender());
    for (TableModel *m : m_connected) {
        if (m != source)
            m->insertColumn(col);
    }
}

void LayoutLockManager::onRowAboutToBeRemoved(int row)
{
    if (m_sync)
        return;

    auto result = QMessageBox::question(
        nullptr, tr("Locked Layout"),
        tr("A row is about to be removed. "
           "Remove row %1 from all tables?")
            .arg(row + 1),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);

    if (result != QMessageBox::Yes) {
        auto *source = qobject_cast<TableModel *>(sender());
        if (source)
            source->cancelRemoval();
        return;
    }

    SyncGuard guard(m_sync);

    TableModel *source = qobject_cast<TableModel *>(sender());
    for (TableModel *m : m_connected) {
        if (m != source)
            m->removeRow(row);
    }
}

void LayoutLockManager::onColumnAboutToBeRemoved(int col)
{
    if (m_sync)
        return;

    auto result = QMessageBox::question(
        nullptr, tr("Locked Layout"),
        tr("A column is about to be removed. "
           "Remove column %1 from all tables?")
            .arg(col + 1),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);

    if (result != QMessageBox::Yes) {
        auto *source = qobject_cast<TableModel *>(sender());
        if (source)
            source->cancelRemoval();
        return;
    }

    SyncGuard guard(m_sync);

    TableModel *source = qobject_cast<TableModel *>(sender());
    for (TableModel *m : m_connected) {
        if (m != source)
            m->removeColumn(col);
    }
}
