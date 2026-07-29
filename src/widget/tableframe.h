#ifndef TABLEFRAME_H
#define TABLEFRAME_H

#include <QFrame>

class TableModel;
class QHeaderView;

namespace Ui {
class TableFrame;
}

class TableFrame : public QFrame
{
    Q_OBJECT

public:
    explicit TableFrame(QWidget *parent = nullptr);
    ~TableFrame();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

public slots:
    void setTableModel(TableModel *model);
    void copySelection();
    void cutSelection();
    void pasteFromClipboard();
    void deleteSelection();
    void insertRowAbove();
    void insertRowBelow();
    void insertColumnLeft();
    void insertColumnRight();
    void removeRowsSelection();
    void removeColumnsSelection();

signals:
    void modified();

private slots:
    void fillDown();
    void fillRight();
    void onHorizontalHeaderContextMenu(int logicalIndex);
    void onVerticalHeaderContextMenu(int logicalIndex);
    void onGridContextMenu(const QPoint &pos);

private:
    void connectModelSignals(TableModel *model);
    void setupHeaderContextMenus();
    bool isRowFullySelected(int row) const;
    bool isColumnFullySelected(int col) const;
    int selectedRowCount() const;
    int selectedColumnCount() const;
    void renameColumn(int index);
    void renameRow(int index);

    Ui::TableFrame *ui;
    TableModel *m_currentModel = nullptr;
};

#endif // TABLEFRAME_H
