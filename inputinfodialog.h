#ifndef INPUTINFODIALOG_H
#define INPUTINFODIALOG_H

#include <QDialog>

namespace Ui
{
    class inputinfodialog;
}

class inputinfodialog : public QDialog
{
    Q_OBJECT

public:
    explicit inputinfodialog(QWidget *parent = nullptr);
    ~inputinfodialog();

    void setInfoText(const QString &text);

private:
    Ui::inputinfodialog *ui;
};

#endif // INPUTINFODIALOG_H
