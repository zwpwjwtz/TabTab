#ifndef LAYOUTLOCKMANAGER_H
#define LAYOUTLOCKMANAGER_H

#include <QObject>
#include <QSet>

class Document;
class Group;
class TableModel;

class LayoutLockManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool locked READ isLocked WRITE setLocked NOTIFY lockedChanged)

public:
    explicit LayoutLockManager(Document *document, QObject *parent = nullptr);
    ~LayoutLockManager();

    bool isLocked() const;
    void setLocked(bool locked);

signals:
    void lockedChanged(bool locked);

private:
    struct SyncGuard {
        bool &flag;
        explicit SyncGuard(bool &f) : flag(f) { flag = true; }
        ~SyncGuard() { flag = false; }
    };

    void connectAll();
    void disconnectAll();
    bool unifyGeometries();
    QList<TableModel *> allModels() const;

    void addModel(TableModel *model);
    void removeModel(TableModel *model);
    void watchGroup(Group *group);

    void onRowInserted(int row);
    void onColumnInserted(int col);
    void onRowAboutToBeRemoved(int row);
    void onColumnAboutToBeRemoved(int col);
    void onGroupInserted(int index);
    void onTableAdded(Group *group, int index);
    void onTableAboutToBeRemoved(Group *group, int index);
    void onGroupAboutToBeRemoved(int index);

    Document *m_document;
    bool m_locked = false;
    bool m_sync = false;
    int m_lockedRow = 0;
    int m_lockedCol = 0;
    QSet<TableModel *> m_connected;
    QSet<Group *> m_connectedGroups;
};

#endif // LAYOUTLOCKMANAGER_H
