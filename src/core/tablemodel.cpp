#include "tablemodel.h"

#include <algorithm>

TableModel::TableModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

int TableModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_data.size();
}

int TableModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    if (m_data.isEmpty())
        return m_columnHeaders.size();
    return m_data.first().size();
}

QVariant TableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return {};

    int row = index.row();
    int col = index.column();
    if (row < 0 || row >= m_data.size() || col < 0 || col >= m_data[row].size())
        return {};

    const CellData &cell = m_data[row][col];

    switch (role) {
    case Qt::DisplayRole:
        return cell.displayText();
    case Qt::EditRole:
        return cell.raw;
    case Qt::TextAlignmentRole:
        if (cell.type == CellData::Integer || cell.type == CellData::Double)
            return QVariant(Qt::AlignLeft | Qt::AlignVCenter);
        return {};
    default:
        return {};
    }
}

bool TableModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || role != Qt::EditRole)
        return false;

    int row = index.row();
    int col = index.column();
    if (row < 0 || row >= m_data.size() || col < 0 || col >= m_data[row].size())
        return false;

    QString text = value.toString();

    if (m_autoParse)
        m_data[row][col] = CellData::parse(text);
    else
        m_data[row][col] = CellData::parseRaw(text);

    emit dataChanged(index, index, {Qt::DisplayRole, Qt::EditRole});
    emit modified();
    return true;
}

QVariant TableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole)
        return {};

    if (orientation == Qt::Horizontal) {
        if (section >= 0 && section < m_columnHeaders.size())
            return m_columnHeaders[section];
        return {};
    }

    if (orientation == Qt::Vertical) {
        if (m_hasRowHeaders && section >= 0 && section < m_rowHeaders.size())
            return m_rowHeaders[section];
        return section + 1;
    }

    return {};
}

Qt::ItemFlags TableModel::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;
    return Qt::ItemIsEditable | Qt::ItemIsSelectable | Qt::ItemIsEnabled;
}

CellData TableModel::cellAt(int row, int col) const
{
    if (row >= 0 && row < m_data.size() && col >= 0 && col < colCount())
        return m_data[row][col];
    return {};
}

void TableModel::setCellAt(int row, int col, const CellData &cell)
{
    if (row < 0 || row >= m_data.size() || col < 0 || col >= colCount())
        return;
    m_data[row][col] = cell;
    emit dataChanged(index(row, col), index(row, col), {Qt::DisplayRole, Qt::EditRole});
    emit modified();
}

void TableModel::setDimensions(int rows, int cols)
{
    beginResetModel();

    int oldRowCount = m_data.size();
    int oldColCount = colCount();

    m_data.resize(rows);
    for (int r = 0; r < rows; ++r) {
        m_data[r].resize(cols);
    }

    if (cols != oldColCount) {
        while (m_columnHeaders.size() < cols)
            m_columnHeaders.append(QString());
        while (m_columnHeaders.size() > cols)
            m_columnHeaders.removeLast();
        for (int c = oldColCount; c < cols; ++c)
            m_columnHeaders[c] = QString::number(c + 1);
    }

    if (m_hasRowHeaders) {
        while (m_rowHeaders.size() < rows)
            m_rowHeaders.append(QString());
        while (m_rowHeaders.size() > rows)
            m_rowHeaders.removeLast();
        for (int r = oldRowCount; r < rows; ++r)
            m_rowHeaders[r] = QString::number(r + 1);
    }

    endResetModel();
}

void TableModel::setColumnHeaders(const QStringList &headers)
{
    m_columnHeaders = headers;
    emit headerDataChanged(Qt::Horizontal, 0, m_columnHeaders.size() - 1);
}

void TableModel::setRowHeaders(const QStringList &headers)
{
    m_rowHeaders = headers;
    m_hasRowHeaders = !headers.isEmpty();
    if (!headers.isEmpty())
        emit headerDataChanged(Qt::Vertical, 0, m_rowHeaders.size() - 1);
}

void TableModel::setHasRowHeaders(bool has)
{
    m_hasRowHeaders = has;
    if (!has)
        m_rowHeaders.clear();
}

void TableModel::setAutoParse(bool enabled)
{
    m_autoParse = enabled;
}

QStringList TableModel::columnHeaders() const
{
    return m_columnHeaders;
}

QStringList TableModel::rowHeaders() const
{
    return m_rowHeaders;
}

bool TableModel::hasRowHeaders() const
{
    return m_hasRowHeaders;
}

bool TableModel::autoParse() const
{
    return m_autoParse;
}

void TableModel::insertRow(int row)
{
    if (row < 0 || row > m_data.size())
        row = m_data.size();

    int cols = colCount();
    QVector<CellData> newRow(cols);

    beginInsertRows(QModelIndex(), row, row);
    m_data.insert(row, newRow);
    endInsertRows();

    if (m_hasRowHeaders) {
        m_rowHeaders.insert(row, QString::number(row + 1));
        emit headerDataChanged(Qt::Vertical, row, m_rowHeaders.size() - 1);
    }

    emit modified();
    emit rowInserted(row);
}

void TableModel::insertColumn(int col)
{
    int cols = colCount();
    if (col < 0 || col > cols)
        col = cols;

    beginInsertColumns(QModelIndex(), col, col);
    for (auto &row : m_data)
        row.insert(col, CellData());
    endInsertColumns();

    m_columnHeaders.insert(col, QString::number(col + 1));
    emit headerDataChanged(Qt::Horizontal, col, m_columnHeaders.size() - 1);
    emit modified();
    emit columnInserted(col);
}

void TableModel::removeRow(int row)
{
    if (row < 0 || row >= m_data.size())
        return;

    emit rowAboutToBeRemoved(row);
    if (m_removalCanceled) {
        m_removalCanceled = false;
        return;
    }

    beginRemoveRows(QModelIndex(), row, row);
    m_data.remove(row);
    endRemoveRows();

    if (m_hasRowHeaders && row < m_rowHeaders.size()) {
        m_rowHeaders.removeAt(row);
        int last = static_cast<int>(m_rowHeaders.size()) - 1;
        emit headerDataChanged(Qt::Vertical, 0, last > 0 ? last : 0);
    }

    emit modified();
}

void TableModel::removeColumn(int col)
{
    int cols = colCount();
    if (col < 0 || col >= cols)
        return;

    emit columnAboutToBeRemoved(col);
    if (m_removalCanceled) {
        m_removalCanceled = false;
        return;
    }

    beginRemoveColumns(QModelIndex(), col, col);
    for (auto &row : m_data)
        row.remove(col);
    endRemoveColumns();

    if (col < m_columnHeaders.size())
        m_columnHeaders.removeAt(col);
    int last = static_cast<int>(m_columnHeaders.size()) - 1;
    emit headerDataChanged(Qt::Horizontal, 0, last > 0 ? last : 0);
    emit modified();
}

void TableModel::fillDown(int startRow, int col, int endRow)
{
    int rows = m_data.size();
    if (startRow < 0 || startRow >= rows || endRow < startRow || endRow >= rows)
        return;
    if (col < 0 || col >= colCount())
        return;

    const CellData &source = m_data[startRow][col];
    for (int r = startRow + 1; r <= endRow; ++r)
        m_data[r][col] = source;

    emit dataChanged(index(startRow + 1, col),
                     index(endRow, col),
                     {Qt::DisplayRole, Qt::EditRole});
    emit modified();
}

void TableModel::fillRight(int row, int startCol, int endCol)
{
    int cols = colCount();
    if (startCol < 0 || startCol >= cols || endCol < startCol || endCol >= cols)
        return;
    if (row < 0 || row >= m_data.size())
        return;

    const CellData &source = m_data[row][startCol];
    for (int c = startCol + 1; c <= endCol; ++c)
        m_data[row][c] = source;

    emit dataChanged(index(row, startCol + 1),
                     index(row, endCol),
                     {Qt::DisplayRole, Qt::EditRole});
    emit modified();
}

void TableModel::clear()
{
    beginResetModel();
    m_data.clear();
    m_columnHeaders.clear();
    m_rowHeaders.clear();
    m_hasRowHeaders = false;
    endResetModel();
}

int TableModel::colCount() const
{
    if (m_data.isEmpty())
        return 0;
    return m_data.first().size();
}
