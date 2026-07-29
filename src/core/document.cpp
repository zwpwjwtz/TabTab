#include "document.h"
#include "group.h"
#include "table.h"
#include "tablemodel.h"

Document::Document(QObject *parent)
    : QObject(parent)
{
}

Document::~Document()
{
    qDeleteAll(m_groups);
    m_groups.clear();
}

int Document::groupCount() const
{
    return m_groups.size();
}

Group *Document::group(int index) const
{
    if (index >= 0 && index < m_groups.size())
        return m_groups[index];
    return nullptr;
}

QVector<Group *> Document::groups() const
{
    return m_groups;
}

void Document::addGroup(Group *group)
{
    group->setParent(this);
    int index = m_groups.size();
    emit groupAboutToBeInserted(index);
    m_groups.append(group);
    emit groupInserted(index);

    connect(group, &Group::tableAboutToBeRemoved, this, [this, group]() {
        for (int i = 0; i < group->tableCount(); ++i) {
            if (group->table(i) == m_activeTable) {
                m_activeTable = nullptr;
                emit activeTableChanged(nullptr);
                return;
            }
        }
    });
}

void Document::insertGroup(int index, Group *group)
{
    if (index < 0 || index > m_groups.size())
        index = m_groups.size();

    group->setParent(this);
    emit groupAboutToBeInserted(index);
    m_groups.insert(index, group);
    emit groupInserted(index);

    connect(group, &Group::tableAboutToBeRemoved, this, [this, group]() {
        for (int i = 0; i < group->tableCount(); ++i) {
            if (group->table(i) == m_activeTable) {
                m_activeTable = nullptr;
                emit activeTableChanged(nullptr);
                return;
            }
        }
    });
}

void Document::removeGroup(int index)
{
    if (index < 0 || index >= m_groups.size())
        return;

    Group *g = m_groups[index];

    bool activeInGroup = false;
    for (int i = 0; i < g->tableCount(); ++i) {
        if (g->table(i) == m_activeTable) {
            activeInGroup = true;
            break;
        }
    }

    if (activeInGroup) {
        m_activeTable = nullptr;
        emit activeTableChanged(nullptr);
    }

    emit groupAboutToBeRemoved(index);
    m_groups.remove(index);
    delete g;
    emit groupRemoved(index);
}

void Document::removeGroup(Group *group)
{
    int idx = m_groups.indexOf(group);
    if (idx >= 0)
        removeGroup(idx);
}

Group *Document::takeGroup(int index)
{
    if (index < 0 || index >= m_groups.size())
        return nullptr;

    Group *g = m_groups[index];

    for (int i = 0; i < g->tableCount(); ++i) {
        if (g->table(i) == m_activeTable) {
            m_activeTable = nullptr;
            emit activeTableChanged(nullptr);
            break;
        }
    }

    emit groupAboutToBeRemoved(index);
    m_groups.remove(index);
    g->setParent(nullptr);
    emit groupRemoved(index);

    return g;
}

Table *Document::activeTable() const
{
    return m_activeTable;
}

void Document::setActiveTable(Table *table)
{
    if (m_activeTable != table) {
        m_activeTable = table;
        emit activeTableChanged(m_activeTable);
    }
}

Table *Document::duplicateTable(Group *group, int tableIndex)
{
    if (!group)
        return nullptr;

    Table *source = group->table(tableIndex);
    if (!source)
        return nullptr;

    auto *newTable = new Table(source->name() + QStringLiteral(" (copy)"));
    newTable->setSourceFilePath(source->sourceFilePath());
    newTable->setImportFormat(source->importFormat());

    TableModel *srcModel = source->model();
    TableModel *dstModel = newTable->model();

    int rows = srcModel->rowCount();
    int cols = srcModel->columnCount();
    dstModel->setDimensions(rows, cols);
    dstModel->setColumnHeaders(srcModel->columnHeaders());
    dstModel->setRowHeaders(srcModel->rowHeaders());
    dstModel->setHasRowHeaders(srcModel->hasRowHeaders());
    dstModel->setAutoParse(srcModel->autoParse());

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            dstModel->setCellAt(r, c, srcModel->cellAt(r, c));
        }
    }

    newTable->setModified(false);
    group->addTable(newTable);
    return newTable;
}

bool Document::hasModified() const
{
    for (Group *g : m_groups) {
        for (int i = 0; i < g->tableCount(); ++i) {
            if (g->table(i)->isModified())
                return true;
        }
    }
    return false;
}

void Document::clear()
{
    if (m_activeTable) {
        m_activeTable = nullptr;
        emit activeTableChanged(nullptr);
    }

    while (!m_groups.isEmpty()) {
        removeGroup(0);
    }
}
