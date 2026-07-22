#ifndef TABLEMODEL_H
#define TABLEMODEL_H

#include <QAbstractTableModel>
#include <QVector>
#include <QStringList>
#include "celldata.h"

class TableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    explicit TableModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

    CellData cellAt(int row, int col) const;
    void setCellAt(int row, int col, const CellData &cell);

    void setDimensions(int rows, int cols);
    void setColumnHeaders(const QStringList &headers);
    void setRowHeaders(const QStringList &headers);
    void setHasRowHeaders(bool has);
    void setAutoParse(bool enabled);

    QStringList columnHeaders() const;
    QStringList rowHeaders() const;
    bool hasRowHeaders() const;
    bool autoParse() const;

    void insertRow(int row);
    void insertColumn(int col);
    void removeRow(int row);
    void removeColumn(int col);

    void fillDown(int startRow, int col, int endRow);
    void fillRight(int row, int startCol, int endCol);

    void clear();

    void cancelRemoval() { m_removalCanceled = true; }

signals:
    void modified();
    void rowInserted(int row);
    void columnInserted(int col);
    void rowAboutToBeRemoved(int row);
    void columnAboutToBeRemoved(int col);

private:
    int colCount() const;

    QVector<QVector<CellData>> m_data;
    QStringList m_columnHeaders;
    QStringList m_rowHeaders;
    bool m_hasRowHeaders = false;
    bool m_autoParse = true;
    bool m_removalCanceled = false;
};

#endif // TABLEMODEL_H
