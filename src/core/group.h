#ifndef GROUP_H
#define GROUP_H

#include <QObject>
#include <QVector>
#include <QString>

class Table;

class Group : public QObject
{
    Q_OBJECT

public:
    explicit Group(const QString &name = QString(), QObject *parent = nullptr);
    ~Group();

    QString name() const;
    void setName(const QString &name);

    QString value() const;
    void setValue(const QString &value);

    bool isKeyValue() const;
    bool isTableContainer() const;

    int tableCount() const;
    Table *table(int index) const;
    QVector<Table *> tables() const;
    void addTable(Table *table);
    void removeTable(int index);
    void removeTable(Table *table);
    int indexOf(Table *table) const;

signals:
    void nameChanged(const QString &name);
    void valueChanged(const QString &value);
    void tableAdded(int index);
    void tableAboutToBeRemoved(int index);
    void tableRemoved(int index);

private:
    QString m_name;
    QString m_value;
    QVector<Table *> m_tables;
};

#endif // GROUP_H
