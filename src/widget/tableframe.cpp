#include "tableframe.h"
#include "ui_tableframe.h"

#include <QApplication>
#include <QClipboard>
#include <QEvent>
#include <QHeaderView>
#include <QInputDialog>
#include <QItemSelectionModel>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QStyledItemDelegate>

#include "core/tablemodel.h"

namespace {

class NoElideDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);

        const QWidget *widget = option.widget;
        QStyle *style = widget ? widget->style() : QApplication::style();

        style->drawPrimitive(QStyle::PE_PanelItemViewItem, &opt, painter, widget);

        QString text = index.data(Qt::DisplayRole).toString();
        if (text.isEmpty())
            return;

        QRect textRect =
            style->subElementRect(QStyle::SE_ItemViewItemText, &opt, widget);

        QPalette::ColorGroup cg = (opt.state & QStyle::State_Enabled)
            ? QPalette::Normal : QPalette::Disabled;
        if (cg == QPalette::Normal && !(opt.state & QStyle::State_Active))
            cg = QPalette::Inactive;

        painter->save();
        if (opt.state & QStyle::State_Selected)
            painter->setPen(opt.palette.color(cg, QPalette::HighlightedText));
        else
            painter->setPen(opt.palette.color(cg, QPalette::Text));
        painter->drawText(textRect, opt.displayAlignment, text);
        painter->restore();
    }
};

} // namespace

TableFrame::TableFrame(QWidget *parent) :
    QFrame(parent),
    ui(new Ui::TableFrame)
{
    ui->setupUi(this);

    ui->tableView->setItemDelegate(new NoElideDelegate(ui->tableView));
    ui->tableView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->tableView, &QTableView::customContextMenuRequested,
            this, &TableFrame::onGridContextMenu);

    ui->tableView->installEventFilter(this);

    connect(ui->buttonCopy, &QPushButton::clicked,
            this, &TableFrame::copySelection);
    connect(ui->buttonPaste, &QPushButton::clicked,
            this, &TableFrame::pasteFromClipboard);
    connect(ui->buttonFillHorizontal, &QPushButton::clicked,
            this, &TableFrame::fillRight);
    connect(ui->buttonFillVertical, &QPushButton::clicked,
            this, &TableFrame::fillDown);
    connect(ui->buttonAddRow, &QPushButton::clicked,
            this, &TableFrame::insertRowBelow);
    connect(ui->buttonAddColumn, &QPushButton::clicked,
            this, &TableFrame::insertColumnRight);

    setupHeaderContextMenus();
}

TableFrame::~TableFrame()
{
    delete ui;
}

void TableFrame::setTableModel(TableModel *model)
{
    if (m_currentModel) {
        disconnect(m_currentModel, nullptr, this, nullptr);
    }

    m_currentModel = model;
    ui->tableView->setModel(model);

    bool hasModel = (model != nullptr);
    ui->buttonCopy->setEnabled(hasModel);
    ui->buttonPaste->setEnabled(hasModel);
    ui->buttonFillHorizontal->setEnabled(hasModel);
    ui->buttonFillVertical->setEnabled(hasModel);
    ui->buttonAddRow->setEnabled(hasModel);
    ui->buttonAddColumn->setEnabled(hasModel);

    if (!model)
        return;

    connectModelSignals(model);
}

void TableFrame::connectModelSignals(TableModel *model)
{
    connect(model, &TableModel::modified, this, [this]() {
        emit modified();
    });
}

void TableFrame::setupHeaderContextMenus()
{
    auto *hHeader = ui->tableView->horizontalHeader();
    hHeader->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(hHeader, &QHeaderView::customContextMenuRequested,
            this, [this, hHeader](const QPoint &pos) {
        int logicalIndex = hHeader->logicalIndexAt(pos);
        if (logicalIndex >= 0)
            onHorizontalHeaderContextMenu(logicalIndex);
    });

    auto *vHeader = ui->tableView->verticalHeader();
    vHeader->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(vHeader, &QHeaderView::customContextMenuRequested,
            this, [this, vHeader](const QPoint &pos) {
        int logicalIndex = vHeader->logicalIndexAt(pos);
        if (logicalIndex >= 0)
            onVerticalHeaderContextMenu(logicalIndex);
    });

    connect(hHeader, &QHeaderView::sectionDoubleClicked,
            this, [this](int logicalIndex) {
        if (selectedColumnCount() == 1)
            renameColumn(logicalIndex);
    });

    connect(vHeader, &QHeaderView::sectionDoubleClicked,
            this, [this](int logicalIndex) {
        if (selectedRowCount() == 1)
            renameRow(logicalIndex);
    });
}

void TableFrame::onHorizontalHeaderContextMenu(int logicalIndex)
{
    if (!m_currentModel)
        return;

    QMenu menu;

    QAction *actionInsertBefore = menu.addAction(tr("Insert Column Before"));
    connect(actionInsertBefore, &QAction::triggered, this, [this, logicalIndex]() {
        m_currentModel->insertColumn(logicalIndex);
    });

    QAction *actionInsertAfter = menu.addAction(tr("Insert Column After"));
    connect(actionInsertAfter, &QAction::triggered, this, [this, logicalIndex]() {
        m_currentModel->insertColumn(logicalIndex + 1);
    });

    int nSelectedCols = selectedColumnCount();
    if (isColumnFullySelected(logicalIndex)) {
        menu.addSeparator();

        if (nSelectedCols == 1) {
            QAction *actionRename = menu.addAction(tr("Rename Column"));
            connect(actionRename, &QAction::triggered, this, [this, logicalIndex]() {
                renameColumn(logicalIndex);
            });
        }

        if (nSelectedCols > 1) {
            QAction *actionRemove = menu.addAction(
                tr("Remove %1 Columns").arg(nSelectedCols));
            connect(actionRemove, &QAction::triggered,
                    this, &TableFrame::removeColumnsSelection);
        } else {
            QAction *actionRemove = menu.addAction(tr("Remove Column"));
            connect(actionRemove, &QAction::triggered, this, [this, logicalIndex]() {
                m_currentModel->removeColumn(logicalIndex);
            });
        }
    }

    menu.exec(QCursor::pos());
}

void TableFrame::onVerticalHeaderContextMenu(int logicalIndex)
{
    if (!m_currentModel)
        return;

    QMenu menu;

    QAction *actionInsertBefore = menu.addAction(tr("Insert Row Before"));
    connect(actionInsertBefore, &QAction::triggered, this, [this, logicalIndex]() {
        m_currentModel->insertRow(logicalIndex);
    });

    QAction *actionInsertAfter = menu.addAction(tr("Insert Row After"));
    connect(actionInsertAfter, &QAction::triggered, this, [this, logicalIndex]() {
        m_currentModel->insertRow(logicalIndex + 1);
    });

    int nSelectedRows = selectedRowCount();
    if (isRowFullySelected(logicalIndex)) {
        menu.addSeparator();

        if (nSelectedRows == 1) {
            QAction *actionRename = menu.addAction(tr("Rename Row"));
            connect(actionRename, &QAction::triggered, this, [this, logicalIndex]() {
                renameRow(logicalIndex);
            });
        }

        if (nSelectedRows > 1) {
            QAction *actionRemove = menu.addAction(
                tr("Remove %1 Rows").arg(nSelectedRows));
            connect(actionRemove, &QAction::triggered,
                    this, &TableFrame::removeRowsSelection);
        } else {
            QAction *actionRemove = menu.addAction(tr("Remove Row"));
            connect(actionRemove, &QAction::triggered, this, [this, logicalIndex]() {
                m_currentModel->removeRow(logicalIndex);
            });
        }
    }

    menu.exec(QCursor::pos());
}

bool TableFrame::isRowFullySelected(int row) const
{
    if (!m_currentModel)
        return false;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    if (!sel)
        return false;

    int cols = m_currentModel->columnCount();
    for (int c = 0; c < cols; ++c) {
        if (!sel->isSelected(m_currentModel->index(row, c)))
            return false;
    }
    return true;
}

bool TableFrame::isColumnFullySelected(int col) const
{
    if (!m_currentModel)
        return false;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    if (!sel)
        return false;

    int rows = m_currentModel->rowCount();
    for (int r = 0; r < rows; ++r) {
        if (!sel->isSelected(m_currentModel->index(r, col)))
            return false;
    }
    return true;
}

int TableFrame::selectedRowCount() const
{
    if (!m_currentModel)
        return 0;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    if (!sel)
        return 0;

    int count = 0;
    for (int r = 0; r < m_currentModel->rowCount(); ++r) {
        if (isRowFullySelected(r))
            ++count;
    }
    return count;
}

int TableFrame::selectedColumnCount() const
{
    if (!m_currentModel)
        return 0;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    if (!sel)
        return 0;

    int count = 0;
    for (int c = 0; c < m_currentModel->columnCount(); ++c) {
        if (isColumnFullySelected(c))
            ++count;
    }
    return count;
}

void TableFrame::copySelection()
{
    if (!m_currentModel)
        return;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    if (!sel)
        return;

    QModelIndexList indexes = sel->selectedIndexes();
    if (indexes.isEmpty())
        return;

    int minRow = indexes.first().row();
    int maxRow = indexes.first().row();
    int minCol = indexes.first().column();
    int maxCol = indexes.first().column();

    for (const QModelIndex &idx : indexes) {
        minRow = qMin(minRow, idx.row());
        maxRow = qMax(maxRow, idx.row());
        minCol = qMin(minCol, idx.column());
        maxCol = qMax(maxCol, idx.column());
    }

    int rows = maxRow - minRow + 1;
    int cols = maxCol - minCol + 1;

    QVector<QVector<QString>> grid(rows, QVector<QString>(cols));

    for (const QModelIndex &idx : indexes) {
        int r = idx.row() - minRow;
        int c = idx.column() - minCol;
        grid[r][c] = m_currentModel->cellAt(idx.row(), idx.column()).exportText();
    }

    QString text;
    for (int r = 0; r < rows; ++r) {
        if (r > 0)
            text += QLatin1Char('\n');
        for (int c = 0; c < cols; ++c) {
            if (c > 0)
                text += QLatin1Char('\t');
            text += grid[r][c];
        }
    }

    QApplication::clipboard()->setText(text);
}

void TableFrame::pasteFromClipboard()
{
    if (!m_currentModel)
        return;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    if (!sel)
        return;

    QModelIndexList indexes = sel->selectedIndexes();
    QModelIndex anchor;
    if (!indexes.isEmpty())
        anchor = indexes.first();
    else
        anchor = ui->tableView->currentIndex();

    if (!anchor.isValid())
        return;

    QString text = QApplication::clipboard()->text();
    if (text.isEmpty())
        return;

    QStringList lines = text.split(QLatin1Char('\n'));
    QList<QStringList> grid;
    for (const QString &line : lines)
        grid.append(line.split(QLatin1Char('\t')));

    int startRow = anchor.row();
    int startCol = anchor.column();

    for (int r = 0; r < grid.size(); ++r) {
        int modelRow = startRow + r;
        if (modelRow >= m_currentModel->rowCount())
            break;

        const QStringList &row = grid[r];
        for (int c = 0; c < row.size(); ++c) {
            int modelCol = startCol + c;
            if (modelCol >= m_currentModel->columnCount())
                break;

            QModelIndex idx = m_currentModel->index(modelRow, modelCol);
            m_currentModel->setData(idx, row[c], Qt::EditRole);
        }
    }
}

void TableFrame::cutSelection()
{
    copySelection();
    deleteSelection();
}

void TableFrame::deleteSelection()
{
    if (!m_currentModel)
        return;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    if (!sel)
        return;

    const QModelIndexList indexes = sel->selectedIndexes();
    for (const QModelIndex &idx : indexes)
        m_currentModel->setData(idx, QString(), Qt::EditRole);
}

void TableFrame::onGridContextMenu(const QPoint &pos)
{
    if (!m_currentModel)
        return;

    QMenu menu;

    QAction *actionCopy = menu.addAction(tr("Copy"));
    actionCopy->setShortcut(QKeySequence::Copy);
    connect(actionCopy, &QAction::triggered, this, &TableFrame::copySelection);

    QAction *actionCut = menu.addAction(tr("Cut"));
    actionCut->setShortcut(QKeySequence::Cut);
    connect(actionCut, &QAction::triggered, this, &TableFrame::cutSelection);

    QAction *actionPaste = menu.addAction(tr("Paste"));
    actionPaste->setShortcut(QKeySequence::Paste);
    connect(actionPaste, &QAction::triggered, this, &TableFrame::pasteFromClipboard);

    menu.addSeparator();

    QAction *actionDelete = menu.addAction(tr("Delete"));
    actionDelete->setShortcut(QKeySequence::Delete);
    connect(actionDelete, &QAction::triggered, this, &TableFrame::deleteSelection);

    QModelIndex index = ui->tableView->indexAt(pos);
    bool hasSelection = index.isValid()
        && !ui->tableView->selectionModel()->selectedIndexes().isEmpty();
    actionCopy->setEnabled(hasSelection);
    actionCut->setEnabled(hasSelection);
    actionDelete->setEnabled(hasSelection);

    menu.exec(ui->tableView->viewport()->mapToGlobal(pos));
}

void TableFrame::fillDown()
{
    if (!m_currentModel)
        return;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    if (!sel)
        return;

    QModelIndexList indexes = sel->selectedIndexes();
    if (indexes.isEmpty())
        return;

    int minRow = indexes.first().row();
    int maxRow = indexes.first().row();
    int minCol = indexes.first().column();
    int maxCol = indexes.first().column();

    for (const QModelIndex &idx : indexes) {
        minRow = qMin(minRow, idx.row());
        maxRow = qMax(maxRow, idx.row());
        minCol = qMin(minCol, idx.column());
        maxCol = qMax(maxCol, idx.column());
    }

    for (int c = minCol; c <= maxCol; ++c)
        m_currentModel->fillDown(minRow, c, maxRow);
}

void TableFrame::fillRight()
{
    if (!m_currentModel)
        return;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    if (!sel)
        return;

    QModelIndexList indexes = sel->selectedIndexes();
    if (indexes.isEmpty())
        return;

    int minRow = indexes.first().row();
    int maxRow = indexes.first().row();
    int minCol = indexes.first().column();
    int maxCol = indexes.first().column();

    for (const QModelIndex &idx : indexes) {
        minRow = qMin(minRow, idx.row());
        maxRow = qMax(maxRow, idx.row());
        minCol = qMin(minCol, idx.column());
        maxCol = qMax(maxCol, idx.column());
    }

    for (int r = minRow; r <= maxRow; ++r)
        m_currentModel->fillRight(r, minCol, maxCol);
}

void TableFrame::insertRowAbove()
{
    if (!m_currentModel)
        return;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    int row = 0;
    if (sel) {
        QModelIndex current = ui->tableView->currentIndex();
        if (current.isValid())
            row = current.row();
    }
    m_currentModel->insertRow(row);
}

void TableFrame::insertRowBelow()
{
    if (!m_currentModel)
        return;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    int row = 0;
    if (sel) {
        QModelIndex current = ui->tableView->currentIndex();
        if (current.isValid())
            row = current.row() + 1;
    }
    m_currentModel->insertRow(row);
}

void TableFrame::insertColumnLeft()
{
    if (!m_currentModel)
        return;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    int col = 0;
    if (sel) {
        QModelIndex current = ui->tableView->currentIndex();
        if (current.isValid())
            col = current.column();
    }
    m_currentModel->insertColumn(col);
}

void TableFrame::insertColumnRight()
{
    if (!m_currentModel)
        return;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    int col = 0;
    if (sel) {
        QModelIndex current = ui->tableView->currentIndex();
        if (current.isValid())
            col = current.column() + 1;
    }
    m_currentModel->insertColumn(col);
}

void TableFrame::removeRowsSelection()
{
    if (!m_currentModel)
        return;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    if (!sel)
        return;

    int rowCount = m_currentModel->rowCount();
    QList<int> rowsToRemove;
    for (int r = 0; r < rowCount; ++r) {
        if (isRowFullySelected(r))
            rowsToRemove.append(r);
    }

    for (int i = rowsToRemove.size() - 1; i >= 0; --i)
        m_currentModel->removeRow(rowsToRemove[i]);
}

void TableFrame::removeColumnsSelection()
{
    if (!m_currentModel)
        return;

    QItemSelectionModel *sel = ui->tableView->selectionModel();
    if (!sel)
        return;

    int colCount = m_currentModel->columnCount();
    QList<int> colsToRemove;
    for (int c = 0; c < colCount; ++c) {
        if (isColumnFullySelected(c))
            colsToRemove.append(c);
    }

    for (int i = colsToRemove.size() - 1; i >= 0; --i)
        m_currentModel->removeColumn(colsToRemove[i]);
}

void TableFrame::renameColumn(int index)
{
    if (!m_currentModel || index < 0 || index >= m_currentModel->columnCount())
        return;

    QString oldName = m_currentModel->headerData(
        index, Qt::Horizontal, Qt::DisplayRole).toString();
    QString newName = QInputDialog::getText(
        this, tr("Rename Column"), tr("New name:"),
        QLineEdit::Normal, oldName);
    if (newName.isEmpty() || newName == oldName)
        return;

    QStringList headers;
    for (int c = 0; c < m_currentModel->columnCount(); ++c)
        headers.append(m_currentModel->headerData(c, Qt::Horizontal, Qt::DisplayRole).toString());
    headers[index] = newName;
    m_currentModel->setColumnHeaders(headers);
}

void TableFrame::renameRow(int index)
{
    if (!m_currentModel || index < 0 || index >= m_currentModel->rowCount())
        return;

    QString oldName = m_currentModel->headerData(
        index, Qt::Vertical, Qt::DisplayRole).toString();
    QString newName = QInputDialog::getText(
        this, tr("Rename Row"), tr("New name:"),
        QLineEdit::Normal, oldName);
    if (newName.isEmpty() || newName == oldName)
        return;

    QStringList headers;
    for (int r = 0; r < m_currentModel->rowCount(); ++r)
        headers.append(m_currentModel->headerData(r, Qt::Vertical, Qt::DisplayRole).toString());
    headers[index] = newName;
    m_currentModel->setRowHeaders(headers);
}

bool TableFrame::eventFilter(QObject *watched, QEvent *event)
{
    if (m_currentModel
        && watched == ui->tableView
        && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_Delete) {
            deleteSelection();
            return true;
        }
    }
    return QFrame::eventFilter(watched, event);
}
