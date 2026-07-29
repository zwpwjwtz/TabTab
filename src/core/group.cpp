#include "group.h"
#include "table.h"

Group::Group(const QString &name, QObject *parent)
    : QObject(parent)
    , m_name(name)
{
}

Group::~Group()
{
    qDeleteAll(m_tables);
    m_tables.clear();
}

QString Group::name() const
{
    return m_name;
}

void Group::setName(const QString &name)
{
    if (m_name != name) {
        m_name = name;
        emit nameChanged(m_name);
    }
}

QString Group::value() const
{
    return m_value;
}

void Group::setValue(const QString &value)
{
    if (m_value != value) {
        m_value = value;
        emit valueChanged(m_value);
    }
}

bool Group::isKeyValue() const
{
    return !m_value.isEmpty() && m_tables.isEmpty();
}

bool Group::isTableContainer() const
{
    return !m_tables.isEmpty();
}

int Group::tableCount() const
{
    return m_tables.size();
}

Table *Group::table(int index) const
{
    if (index >= 0 && index < m_tables.size())
        return m_tables[index];
    return nullptr;
}

QVector<Table *> Group::tables() const
{
    return m_tables;
}

void Group::addTable(Table *table)
{
    if (isKeyValue())
        return;

    table->setParent(this);
    int index = m_tables.size();
    m_tables.append(table);
    emit tableAdded(index);
}

void Group::removeTable(int index)
{
    if (index < 0 || index >= m_tables.size())
        return;

    emit tableAboutToBeRemoved(index);
    Table *t = m_tables.takeAt(index);
    delete t;
    emit tableRemoved(index);
}

void Group::removeTable(Table *table)
{
    int idx = indexOf(table);
    if (idx >= 0)
        removeTable(idx);
}

int Group::indexOf(Table *table) const
{
    return m_tables.indexOf(table);
}
