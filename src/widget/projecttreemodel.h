#ifndef PROJECTTREEMODEL_H
#define PROJECTTREEMODEL_H

#include <QAbstractItemModel>

class Document;
class Group;
class Table;

class ProjectTreeModel : public QAbstractItemModel
{
    Q_OBJECT

public:
    explicit ProjectTreeModel(QObject *parent = nullptr);

    void setDocument(Document *document);
    Document *document() const;

    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &index) const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;

    Table *tableForIndex(const QModelIndex &index) const;

signals:
    void groupInsertComplete(int index);

private slots:
    void onGroupAboutToBeInserted(int index);
    void onGroupInserted(int index);
    void onGroupAboutToBeRemoved(int index);
    void onGroupRemoved(int index);

    void onTableAdded(int groupIndex, int tableIndex);
    void onTableAboutToBeRemoved(int groupIndex, int tableIndex);
    void onTableRemoved(int groupIndex, int tableIndex);
    void onGroupNameChanged(Group *group);
    void onGroupValueChanged(Group *group);
    void onTableNameChanged(Table *table);

private:
    Group *findGroupForTable(Table *table) const;

    Document *m_document = nullptr;
};

#endif // PROJECTTREEMODEL_H
