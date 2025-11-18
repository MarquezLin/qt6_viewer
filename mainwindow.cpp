#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QVBoxLayout>
#include <QPushButton>
#include <QComboBox>
#include <QMessageBox>
#include <QPixmap>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->labelView->setMinimumSize(640, 360);
    ui->labelView->setAlignment(Qt::AlignCenter);

    gcap_device_info_t list[16];

    int n = 0;
    if (gcap_enumerate(list, 16, &n) == GCAP_OK)
    {
        for (int i = 0; i < n; ++i)
            ui->comboDevice->addItem(QString::fromUtf8(list[i].name), i);
    }

    if (ui->comboDevice->count() > 0)
    {
        ui->comboDevice->setCurrentIndex(0);
        deviceIndex_ = ui->comboDevice->itemData(0).toInt();
    }

    connect(ui->comboDevice, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int idx)
            { deviceIndex_ = ui->comboDevice->itemData(idx).toInt(); });

    connect(ui->btnStart, &QPushButton::clicked, this, &MainWindow::onStart);
    connect(ui->btnStop, &QPushButton::clicked, this, &MainWindow::onStop);
    connect(this, &MainWindow::sigFrame, this, &MainWindow::onFrameArrived);

    // auto *c = new QWidget;
    // setCentralWidget(c);
    // auto *lay = new QVBoxLayout(c);

    // auto *row = new QWidget;
    // auto *rlay = new QHBoxLayout(row);
    // auto *cb = new QComboBox;
    // auto *btnStart = new QPushButton("Start");
    // auto *btnStop = new QPushButton("Stop");
    // rlay->addWidget(cb);
    // rlay->addWidget(btnStart);
    // rlay->addWidget(btnStop);
    // lay->addWidget(row);

    // view_ = new QLabel;
    // view_->setMinimumSize(640, 360);
    // view_->setAlignment(Qt::AlignCenter);
    // lay->addWidget(view_, /*stretch*/ 1);

    // // enumerate devices
    // gcap_device_info_t list[16];
    // int n = 0;
    // if (gcap_enumerate(list, 16, &n) == GCAP_OK)
    // {
    //     for (int i = 0; i < n; ++i)
    //         cb->addItem(QString::fromUtf8(list[i].name), i);
    // }
    // // ★ 確保第一次就有正確的 deviceIndex_
    // if (cb->count() > 0)
    // {
    //     cb->setCurrentIndex(0);
    //     deviceIndex_ = cb->itemData(0).toInt();
    // }

    // connect(cb, &QComboBox::currentIndexChanged, this, [=](int idx)
    //         { deviceIndex_ = cb->itemData(idx).toInt(); });
    // connect(btnStart, &QPushButton::clicked, this, &MainWindow::onStart);
    // connect(btnStop, &QPushButton::clicked, this, &MainWindow::onStop);
    // connect(this, &MainWindow::sigFrame, this, &MainWindow::onFrameArrived);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onStart()
{
    if (h_)
        return;

    gcap_status_t st = gcap_open(deviceIndex_, &h_);
    if (st != GCAP_OK)
    {
        QMessageBox::warning(this, "gcapture",
                             QString("open fail: %1").arg(gcap_strerror(st)));
        h_ = nullptr;
        return;
    }

    gcap_profile_t p{1280, 720, 60, 1, GCAP_FMT_NV12};
    gcap_set_profile(h_, &p);
    gcap_set_buffers(h_, 6, 0);
    gcap_set_callbacks(h_, &MainWindow::s_vcb, &MainWindow::s_ecb, this);
    gcap_start(h_);
}

void MainWindow::onStop()
{
    if (!h_)
        return;
    gcap_stop(h_);
    gcap_close(h_);
    h_ = nullptr;
}

void MainWindow::s_vcb(const gcap_frame_t *f, void *u)
{
    auto *self = static_cast<MainWindow *>(u);
    // 這裡 f 是 BGRA 一張圖，直接包成 QImage
    QImage img((const uchar *)f->data[0], f->width, f->height, f->stride[0], QImage::Format_ARGB32);
    self->sigFrame(img.copy()); // copy 確保 thread-safe
}
void MainWindow::s_ecb(gcap_status_t, const char *m, void *u)
{
    auto *self = static_cast<MainWindow *>(u);
    QMetaObject::invokeMethod(self, [self, m]
                              { QMessageBox::warning(self, "gcapture", QString::fromUtf8(m)); });
}
void MainWindow::onFrameArrived(const QImage &img)
{
    // view_->setPixmap(QPixmap::fromImage(img).scaled(view_->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    ui->labelView->setPixmap(QPixmap::fromImage(img).scaled(ui->labelView->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}
