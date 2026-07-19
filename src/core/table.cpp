#include "table.h"
#include "tablemodel.h"

Table::Table(const QString &name, QObject *parent)
    : QObject(parent)
    , m_name(name)
    , m_model(new TableModel(this))
{
    connect(m_model, &TableModel::modified, this, &Table::onModelModified);
}

Table::~Table()
{
}

QString Table::name() const
{
    return m_name;
}

void Table::setName(const QString &name)
{
    if (m_name != name) {
        m_name = name;
        emit nameChanged(m_name);
    }
}

TableModel *Table::model() const
{
    return m_model;
}

QString Table::sourceFilePath() const
{
    return m_sourceFilePath;
}

void Table::setSourceFilePath(const QString &path)
{
    m_sourceFilePath = path;
}

QString Table::importFormat() const
{
    return m_importFormat;
}

void Table::setImportFormat(const QString &format)
{
    m_importFormat = format;
}

bool Table::isModified() const
{
    return m_modified;
}

void Table::setModified(bool modified)
{
    if (m_modified != modified) {
        m_modified = modified;
        emit modifiedChanged(m_modified);
    }
}

void Table::onModelModified()
{
    if (!m_modified) {
        m_modified = true;
        emit modifiedChanged(true);
    }
}
