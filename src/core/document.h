#ifndef DOCUMENT_H
#define DOCUMENT_H

#include <QObject>
#include <QVector>
#include <QString>

class Group;
class Table;
class TableModel;

class Document : public QObject
{
    Q_OBJECT

public:
    explicit Document(QObject *parent = nullptr);
    ~Document();

    int groupCount() const;
    Group *group(int index) const;
    QVector<Group *> groups() const;

    void addGroup(Group *group);
    void insertGroup(int index, Group *group);
    void removeGroup(int index);
    void removeGroup(Group *group);
    Group *takeGroup(int index);

    Table *activeTable() const;
    void setActiveTable(Table *table);

    Table *duplicateTable(Group *group, int tableIndex);

    bool hasModified() const;

    void clear();

signals:
    void groupAboutToBeInserted(int index);
    void groupInserted(int index);
    void groupAboutToBeRemoved(int index);
    void groupRemoved(int index);
    void activeTableChanged(Table *table);

private:
    QVector<Group *> m_groups;
    Table *m_activeTable = nullptr;
};

#endif // DOCUMENT_H
