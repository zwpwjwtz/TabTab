#include "projecttreemodel.h"

#include "core/document.h"
#include "core/group.h"
#include "core/table.h"
#include "core/tablemodel.h"

ProjectTreeModel::ProjectTreeModel(QObject *parent)
    : QAbstractItemModel(parent)
{
}

void ProjectTreeModel::setDocument(Document *document)
{
    if (m_document == document)
        return;

    if (m_document) {
        disconnect(m_document, nullptr, this, nullptr);
        for (int i = 0; i < m_document->groupCount(); ++i) {
            Group *g = m_document->group(i);
            if (g)
                disconnect(g, nullptr, this, nullptr);
        }
    }

    beginResetModel();
    m_document = document;
    endResetModel();

    if (!m_document)
        return;

    connect(m_document, &Document::groupAboutToBeInserted,
            this, &ProjectTreeModel::onGroupAboutToBeInserted);
    connect(m_document, &Document::groupInserted,
            this, &ProjectTreeModel::onGroupInserted,
            Qt::QueuedConnection);
    connect(m_document, &Document::groupAboutToBeRemoved,
            this, &ProjectTreeModel::onGroupAboutToBeRemoved);
    connect(m_document, &Document::groupRemoved,
            this, &ProjectTreeModel::onGroupRemoved,
            Qt::QueuedConnection);
}

Document *ProjectTreeModel::document() const
{
    return m_document;
}

QModelIndex ProjectTreeModel::index(int row, int column, const QModelIndex &parent) const
{
    if (!m_document)
        return {};

    if (!parent.isValid()) {
        if (row >= 0 && row < m_document->groupCount())
            return createIndex(row, column, m_document->group(row));
        return {};
    }

    auto *group = static_cast<Group *>(parent.internalPointer());
    if (group && row >= 0 && row < group->tableCount())
        return createIndex(row, column, group->table(row));

    return {};
}

QModelIndex ProjectTreeModel::parent(const QModelIndex &index) const
{
    if (!index.isValid() || !m_document)
        return {};

    void *ptr = index.internalPointer();
    if (!ptr)
        return {};

    auto *table = static_cast<Table *>(ptr);

    auto *obj = static_cast<QObject *>(ptr);
    if (qobject_cast<Table *>(obj)) {
        Group *group = findGroupForTable(table);
        if (!group)
            return {};
        int row = m_document->groups().indexOf(group);
        if (row >= 0)
            return createIndex(row, 0, group);
        return {};
    }

    return {};
}

int ProjectTreeModel::rowCount(const QModelIndex &parent) const
{
    if (!m_document)
        return 0;

    if (!parent.isValid())
        return m_document->groupCount();

    auto *group = static_cast<Group *>(parent.internalPointer());
    if (group && m_document->groups().contains(group))
        return group->tableCount();

    return 0;
}

int ProjectTreeModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return 2;
}

QVariant ProjectTreeModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || !m_document)
        return {};

    void *ptr = index.internalPointer();
    if (!ptr)
        return {};

    auto *obj = static_cast<QObject *>(ptr);

    if (auto *group = qobject_cast<Group *>(obj)) {
        if (role == Qt::DisplayRole || role == Qt::EditRole) {
            if (index.column() == 0)
                return group->name();
            if (index.column() == 1 && group->isKeyValue())
                return group->value();
        }
        return {};
    }

    if (auto *table = qobject_cast<Table *>(obj)) {
        if (role == Qt::DisplayRole || role == Qt::EditRole) {
            if (index.column() == 0)
                return table->name();
            if (index.column() == 1) {
                int rows = table->model()->rowCount();
                int cols = table->model()->columnCount();
                return QStringLiteral("%1 \u00D7 %2")
                    .arg(rows).arg(cols);
            }
        }
        return {};
    }

    return {};
}

QVariant ProjectTreeModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return {};

    if (section == 0)
        return tr("Name");
    if (section == 1)
        return tr("Info");
    return {};
}

Qt::ItemFlags ProjectTreeModel::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;

    Qt::ItemFlags f = Qt::ItemIsSelectable | Qt::ItemIsEnabled;

    auto *obj = static_cast<QObject *>(index.internalPointer());
    if (auto *group = qobject_cast<Group *>(obj)) {
        if (index.column() == 0
            || (index.column() == 1 && group->isKeyValue()))
            f |= Qt::ItemIsEditable;
    } else if (qobject_cast<Table *>(obj)) {
        if (index.column() == 0)
            f |= Qt::ItemIsEditable;
    }

    return f;
}

bool ProjectTreeModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || role != Qt::EditRole)
        return false;

    auto *obj = static_cast<QObject *>(index.internalPointer());

    if (auto *group = qobject_cast<Group *>(obj)) {
        if (index.column() == 0) {
            group->setName(value.toString());
        } else if (index.column() == 1 && group->isKeyValue()) {
            group->setValue(value.toString());
        } else {
            return false;
        }
        emit dataChanged(index, index, {Qt::DisplayRole});
        return true;
    }

    if (auto *table = qobject_cast<Table *>(obj)) {
        table->setName(value.toString());
        emit dataChanged(index, index, {Qt::DisplayRole});
        return true;
    }

    return false;
}

Table *ProjectTreeModel::tableForIndex(const QModelIndex &index) const
{
    if (!index.isValid())
        return nullptr;

    auto *obj = static_cast<QObject *>(index.internalPointer());
    return qobject_cast<Table *>(obj);
}

void ProjectTreeModel::onGroupAboutToBeInserted(int index)
{
    beginInsertRows(QModelIndex(), index, index);
}

void ProjectTreeModel::onGroupInserted(int index)
{
    endInsertRows();

    Group *group = m_document->group(index);
    if (!group)
        return;

    connect(group, &Group::nameChanged, this, [this, group]() {
        onGroupNameChanged(group);
    });

    connect(group, &Group::valueChanged, this, [this, group]() {
        onGroupValueChanged(group);
    });

    connect(group, &Group::tableAdded, this, [this, group](int tableIndex) {
        int gIdx = m_document->groups().indexOf(group);
        if (gIdx >= 0)
            onTableAdded(gIdx, tableIndex);
    });

    connect(group, &Group::tableAboutToBeRemoved, this, [this, group](int tableIndex) {
        int gIdx = m_document->groups().indexOf(group);
        if (gIdx >= 0)
            onTableAboutToBeRemoved(gIdx, tableIndex);
    });

    connect(group, &Group::tableRemoved, this, [this, group](int tableIndex) {
        int gIdx = m_document->groups().indexOf(group);
        if (gIdx >= 0)
            onTableRemoved(gIdx, tableIndex);
    });

    emit groupInsertComplete(index);
}

void ProjectTreeModel::onGroupAboutToBeRemoved(int index)
{
    Group *group = m_document->group(index);
    if (group)
        disconnect(group, nullptr, this, nullptr);

    beginRemoveRows(QModelIndex(), index, index);
}

void ProjectTreeModel::onGroupRemoved(int index)
{
    Q_UNUSED(index);
    endRemoveRows();
}

void ProjectTreeModel::onTableAdded(int groupIndex, int tableIndex)
{
    QModelIndex parent = this->index(groupIndex, 0, QModelIndex());
    beginInsertRows(parent, tableIndex, tableIndex);

    Group *group = m_document->group(groupIndex);
    if (group) {
        Table *table = group->table(tableIndex);
        if (table) {
            connect(table, &Table::nameChanged, this, [this, table]() {
                onTableNameChanged(table);
            });
        }
    }

    endInsertRows();
}

void ProjectTreeModel::onTableAboutToBeRemoved(int groupIndex, int tableIndex)
{
    Group *group = m_document->group(groupIndex);
    if (group) {
        Table *table = group->table(tableIndex);
        if (table)
            disconnect(table, nullptr, this, nullptr);
    }

    QModelIndex parent = this->index(groupIndex, 0, QModelIndex());
    beginRemoveRows(parent, tableIndex, tableIndex);
}

void ProjectTreeModel::onTableRemoved(int groupIndex, int tableIndex)
{
    Q_UNUSED(groupIndex);
    Q_UNUSED(tableIndex);
    endRemoveRows();
}

void ProjectTreeModel::onGroupNameChanged(Group *group)
{
    if (!m_document)
        return;
    int row = m_document->groups().indexOf(group);
    if (row >= 0) {
        QModelIndex idx = this->index(row, 0, QModelIndex());
        emit dataChanged(idx, idx, {Qt::DisplayRole});
    }
}

void ProjectTreeModel::onGroupValueChanged(Group *group)
{
    if (!m_document)
        return;
    int row = m_document->groups().indexOf(group);
    if (row >= 0) {
        QModelIndex idx = this->index(row, 1, QModelIndex());
        emit dataChanged(idx, idx, {Qt::DisplayRole});
    }
}

void ProjectTreeModel::onTableNameChanged(Table *table)
{
    if (!m_document)
        return;
    Group *group = findGroupForTable(table);
    if (!group)
        return;
    int gRow = m_document->groups().indexOf(group);
    if (gRow < 0)
        return;
    int tRow = group->indexOf(table);
    if (tRow < 0)
        return;

    QModelIndex idx = this->index(tRow, 0, this->index(gRow, 0, QModelIndex()));
    emit dataChanged(idx, idx, {Qt::DisplayRole});
}

Group *ProjectTreeModel::findGroupForTable(Table *table) const
{
    if (!m_document || !table)
        return nullptr;

    for (int i = 0; i < m_document->groupCount(); ++i) {
        Group *g = m_document->group(i);
        if (g && g->indexOf(table) >= 0)
            return g;
    }
    return nullptr;
}
