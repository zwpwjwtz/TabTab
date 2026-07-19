#ifndef TABLEFRAME_H
#define TABLEFRAME_H

#include <QFrame>

namespace Ui {
class TableFrame;
}

class TableFrame : public QFrame
{
    Q_OBJECT

public:
    explicit TableFrame(QWidget *parent = nullptr);
    ~TableFrame();

private:
    Ui::TableFrame *ui;
};

#endif // TABLEFRAME_H
