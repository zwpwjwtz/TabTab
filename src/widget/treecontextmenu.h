#ifndef TREECONTEXTMENU_H
#define TREECONTEXTMENU_H

#include <QObject>

class QTreeView;
class ProjectTreeModel;
class QMenu;

class TreeContextMenu : public QObject
{
    Q_OBJECT

public:
    explicit TreeContextMenu(QTreeView *tree, ProjectTreeModel *model,
                             QObject *parent = nullptr);

signals:
    void addGroupRequested();
    void addTableRequested();
    void deleteRequested();
    void duplicateTableRequested();
    void renameRequested();
    void exportSingleRequested();

private slots:
    void onCustomContextMenu(const QPoint &pos);

private:
    QMenu *buildGroupMenu();
    QMenu *buildTableMenu();

    QTreeView *m_tree;
    ProjectTreeModel *m_model;
};

#endif // TREECONTEXTMENU_H
