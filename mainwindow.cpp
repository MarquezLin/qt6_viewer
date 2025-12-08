#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QVBoxLayout>
#include <QPushButton>
#include <QComboBox>
#include <QMessageBox>
#include <QPixmap>
#include <QWindow>
#include <QScreen>
#include <QGuiApplication>
#include "display_info.h"
#include <QDialog>
#include <QPlainTextEdit>
#include <QTextEdit>
#include "edid_reader.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->labelView->setMinimumSize(640, 360);
    ui->labelView->setAlignment(Qt::AlignCenter);

    ui->comboBackend->addItem("WinMF GPU", 1);
    ui->comboBackend->addItem("WinMF CPU", 0);
    ui->comboBackend->addItem("DirectShow", 2);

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
    connect(this, &MainWindow::sigFrame, this, &MainWindow::onFrameArrived, Qt::QueuedConnection);
    if (ui->btnShowEdid)
        connect(ui->btnShowEdid, &QPushButton::clicked, this, &MainWindow::onShowEdid);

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

    int backend = ui->comboBackend ? ui->comboBackend->currentData().toInt() : 1;
    gcap_set_backend(backend);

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
    // 先存 pts 給 UI 計算 FPS
    self->lastFramePtsNs_ = f->pts_ns;
    // 這裡 f 是 BGRA 一張圖，直接包成 QImage
    QImage img((const uchar *)f->data[0], f->width, f->height, f->stride[0], QImage::Format_ARGB32);
    self->sigFrame(img.copy()); // copy 確保 thread-safe
    // emit self->sigFrame(img.copy());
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
    // ui->labelView->setPixmap(QPixmap::fromImage(img).scaled(ui->labelView->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));

    // 計算即時 FPS（用 pts 平滑）
    static double avgFps = 0.0;
    static uint64_t lastPts = 0;
    if (lastPts != 0)
    {
        uint64_t now = lastFramePtsNs_; // 你可以在 s_vcb 把 f->pts_ns 存進 self->lastFramePtsNs_
        double fps = 1e9 / double(now - lastPts);
        if (fps > 0.0)
            avgFps = (avgFps <= 0.0) ? fps : (avgFps * 0.9 + fps * 0.1);
    }
    lastPts = lastFramePtsNs_;

    // 顯示輸入影像與顯示器資訊
    QScreen *scr = nullptr;
    if (auto *w = windowHandle())
        scr = w->screen();
    if (!scr)
        scr = QGuiApplication::primaryScreen();

    const QSize sz = scr ? scr->size() : QSize();
    const double hz = scr && scr->refreshRate() > 0 ? scr->refreshRate() : 60.0;
    const int bpp = scr ? scr->depth() : 32;
    const int bpc = (bpp >= 24) ? bpp / 4 : bpp / 3;

    // --- 再用 WinAPI + DXGI 查「這個視窗實際在哪個螢幕輸出」 ---
    HWND hwnd = reinterpret_cast<HWND>(this->windowHandle()->winId());
    HMONITOR hmon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);

    GpuDisplayInfo gpu = queryDisplayInfoForMonitor(hmon);

    QString gpuInfoStr;
    if (gpu.valid)
    {
        gpuInfoStr = QString(
                         "Output Color Depth: %1 bpc\n"
                         "Output Color Format: %2\n"
                         "Output Dynamic Range: %3\n"
                         "Color Space / HDR: %4")
                         .arg(gpu.bitsPerColor)
                         .arg(gpu.colorSpaceStr)
                         .arg(gpu.dynamicRangeStr)
                         .arg(gpu.gamutStr);
    }
    else
    {
        gpuInfoStr = "Unable to read GPU color information";
    }

    ui->labelinfo1->setText(
        QString("Input: %1x%2 @ %3 fps\n"
                "Desktop: %4x%5 @ %6 Hz, %7 bpp (%8 bpc x4)\n"
                "%9")
            .arg(img.width())
            .arg(img.height())
            .arg(avgFps, 0, 'f', 2)
            .arg(sz.width())
            .arg(sz.height())
            .arg(hz, 0, 'f', 2)
            .arg(bpp)
            .arg(bpc)
            .arg(gpuInfoStr));

    // ui->labelView->setPixmap(QPixmap::fromImage(img));
}

void MainWindow::onShowEdid()
{
#ifdef _WIN32
    if (!windowHandle())
    {
        QMessageBox::warning(this, tr("EDID"), tr("No window handle available"));
        return;
    }

    HWND hwnd = reinterpret_cast<HWND>(windowHandle()->winId());
    EdidResult res = readEdidForWindow(hwnd);

    if (!res.ok)
    {
        QMessageBox::warning(this, tr("EDID"),
                             tr("Failed to read/parse EDID:\n%1").arg(res.error));
        return;
    }

    // 把 raw EDID 轉成 hex dump
    QString hex;
    const QByteArray &raw = res.raw;
    for (int i = 0; i < raw.size(); ++i)
    {
        if (i % 16 == 0)
            hex += QString("\n%1: ").arg(i, 4, 16, QLatin1Char('0')).toUpper();

        hex += QString("%1 ").arg(static_cast<quint8>(raw[i]), 2, 16, QLatin1Char('0')).toUpper();
    }

    // 解析 summary（highLevelText = HTML, basicText = 純文字）
    EdidSummary sum = summarizeEdid(raw, res.decoded);

    // 組成整體 HTML
    QString html;

    // 1) 高階摘要（已經是 HTML + <br>）
    if (!sum.highLevelText.isEmpty())
    {
        html += sum.highLevelText;
        html += "<br><br>";
    }

    // 2) basicText：現在 summarizeEdidBasic 已經回傳 HTML
    if (!sum.basicText.isEmpty())
    {
        html += sum.basicText;
        html += "<br><br>";
    }

    // 3) Source / Size 資訊
    html += tr("Source: %1<br>Size: %2 bytes<br>")
                .arg(res.sourceName.toHtmlEscaped())
                .arg(raw.size());
    html += "<br><br>";

    // 4) Raw EDID（hex dump）
    html += "<b>Raw EDID</b>";
    html += hex.toHtmlEscaped().replace("\n", "<br>");
    html += "<br><br>";

    // 5) edid-decode 原始輸出
    html += "<b>Decoded by edid-decode</b><br>";
    if (res.decoded.isEmpty())
    {
        html += tr("(No output from edid-decode)");
    }
    else
    {
        html += res.decoded.toHtmlEscaped().replace("\n", "<br>");
    }

    // 顯示對話框（改用 QTextEdit + setHtml）
    QDialog dlg(this);
    dlg.setWindowTitle(tr("EDID Viewer"));
    QVBoxLayout *layout = new QVBoxLayout(&dlg);

    auto *edit = new QTextEdit(&dlg);
    edit->setReadOnly(true);
    edit->setHtml(html);

    layout->addWidget(edit);
    dlg.resize(800, 600);
    dlg.exec();
#else
    QMessageBox::information(this, tr("EDID"),
                             tr("EDID viewer is only implemented on Windows."));
#endif
}
