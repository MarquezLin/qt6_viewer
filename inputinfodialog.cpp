#include "inputinfodialog.h"
#include "ui_inputinfodialog.h"

inputinfodialog::inputinfodialog(QWidget *parent)
    : QDialog(parent), ui(new Ui::inputinfodialog)
{
    ui->setupUi(this);
    setModal(false);
}

inputinfodialog::~inputinfodialog()
{
    delete ui;
}

void inputinfodialog::setInfoText(const QString &text)
{
    // 如果你用的是 QPlainTextEdit
    ui->plainTextInfo->setPlainText(text);

    // 若改用 QLabel，就改成：
    // ui->labelInfo->setText(text);
}