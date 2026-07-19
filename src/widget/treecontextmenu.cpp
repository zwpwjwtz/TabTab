#include "treecontextmenu.h"
#include "projecttreemodel.h"

#include <QMenu>
#include <QTreeView>
#include <QAction>

#include "core/group.h"
#include "core/table.h"

TreeContextMenu::TreeContextMenu(QTreeView *tree, ProjectTreeModel *model,
                                 QObject *parent)
    : QObject(parent)
    , m_tree(tree)
    , m_model(model)
{
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tree, &QWidget::customContextMenuRequested,
            this, &TreeContextMenu::onCustomContextMenu);
}

void TreeContextMenu::onCustomContextMenu(const QPoint &pos)
{
    QModelIndex index = m_tree->indexAt(pos);
    if (!index.isValid())
        return;

    QMenu *menu = nullptr;

    auto *obj = static_cast<QObject *>(index.internalPointer());
    if (qobject_cast<Group *>(obj))
        menu = buildGroupMenu();
    else if (qobject_cast<Table *>(obj))
        menu = buildTableMenu();

    if (menu) {
        menu->exec(m_tree->viewport()->mapToGlobal(pos));
        delete menu;
    }
}

QMenu *TreeContextMenu::buildGroupMenu()
{
    auto *menu = new QMenu(m_tree);

    QAction *addTable = menu->addAction(tr("Add Table"));
    connect(addTable, &QAction::triggered,
            this, &TreeContextMenu::addTableRequested);

    menu->addSeparator();

    QAction *del = menu->addAction(tr("Delete"));
    connect(del, &QAction::triggered,
            this, &TreeContextMenu::deleteRequested);

    QAction *rename = menu->addAction(tr("Rename"));
    connect(rename, &QAction::triggered,
            this, &TreeContextMenu::renameRequested);

    return menu;
}

QMenu *TreeContextMenu::buildTableMenu()
{
    auto *menu = new QMenu(m_tree);

    QAction *del = menu->addAction(tr("Delete"));
    connect(del, &QAction::triggered,
            this, &TreeContextMenu::deleteRequested);

    QAction *dup = menu->addAction(tr("Duplicate"));
    connect(dup, &QAction::triggered,
            this, &TreeContextMenu::duplicateTableRequested);

    menu->addSeparator();

    QAction *rename = menu->addAction(tr("Rename"));
    connect(rename, &QAction::triggered,
            this, &TreeContextMenu::renameRequested);

    QAction *exportTable = menu->addAction(tr("Export Single Table..."));
    connect(exportTable, &QAction::triggered,
            this, &TreeContextMenu::exportSingleRequested);

    return menu;
}
