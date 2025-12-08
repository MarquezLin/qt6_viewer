#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QImage>
#include <QLabel>
#include "../../include/gcapture.h"
#include <cstdint>

QT_BEGIN_NAMESPACE
namespace Ui
{
    class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onStart();
    void onStop();
    void onShowEdid();
    void onFrameArrived(const QImage &);

private:
    Ui::MainWindow *ui;
    QLabel *view_;
    gcap_handle h_{};
    int deviceIndex_ = 0;
    // ---- 新增：把每一幀的 pts 存下來，讓 UI 端能計算 FPS
    uint64_t lastFramePtsNs_ = 0;

    static void s_vcb(const gcap_frame_t *f, void *u);
    static void s_ecb(gcap_status_t c, const char *m, void *u);
signals:
    void sigFrame(const QImage &);
};
#endif // MAINWINDOW_H
