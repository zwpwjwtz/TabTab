#ifndef TABLEFRAME_H
#define TABLEFRAME_H

#include <QFrame>

class TableModel;

namespace Ui {
class TableFrame;
}

class TableFrame : public QFrame
{
    Q_OBJECT

public:
    explicit TableFrame(QWidget *parent = nullptr);
    ~TableFrame();

public slots:
    void setTableModel(TableModel *model);
    void copySelection();
    void pasteFromClipboard();

signals:
    void modified();

private slots:
    void fillDown();
    void fillRight();

private:
    void connectModelSignals(TableModel *model);

    Ui::TableFrame *ui;
    TableModel *m_currentModel = nullptr;
};

#endif // TABLEFRAME_H
