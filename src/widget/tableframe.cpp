#include "tableframe.h"
#include "ui_tableframe.h"

#include <QClipboard>
#include <QApplication>
#include <QItemSelectionModel>

#include "core/tablemodel.h"

TableFrame::TableFrame(QWidget *parent) :
    QFrame(parent),
    ui(new Ui::TableFrame)
{
    ui->setupUi(this);

    connect(ui->buttonCopy, &QPushButton::clicked,
            this, &TableFrame::copySelection);
    connect(ui->buttonPaste, &QPushButton::clicked,
            this, &TableFrame::pasteFromClipboard);
    connect(ui->buttonFillHorizontal, &QPushButton::clicked,
            this, &TableFrame::fillRight);
    connect(ui->buttonFillVertical, &QPushButton::clicked,
            this, &TableFrame::fillDown);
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
    for (const QString &line : lines) {
        grid.append(line.split(QLatin1Char('\t')));
    }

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
