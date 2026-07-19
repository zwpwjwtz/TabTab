#include "tableframe.h"
#include "ui_tableframe.h"

TableFrame::TableFrame(QWidget *parent) :
    QFrame(parent),
    ui(new Ui::TableFrame)
{
    ui->setupUi(this);
}

TableFrame::~TableFrame()
{
    delete ui;
}
