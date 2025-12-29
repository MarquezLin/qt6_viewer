#include "inputinfodialog.h"
#include "ui_inputinfodialog.h"
#include <gcapture.h>
#include <gcap_audio.h>

inputinfodialog::inputinfodialog(QWidget *parent)
    : QDialog(parent), ui(new Ui::inputinfodialog)
{
    ui->setupUi(this);
    setModal(false);

    // ---- Audio devices (SDK) ----
    int count = gcap_get_audio_device_count();
    if (count > 0)
    {
        audioDevices_.resize(count);
        int n = gcap_enum_audio_devices(audioDevices_.data(), count);

        for (int i = 0; i < n; ++i)
        {
            ui->comboAudioDevice->addItem(audioDevices_[i].name);
        }

        connect(ui->comboAudioDevice,
                QOverload<int>::of(&QComboBox::currentIndexChanged),
                this,
                &inputinfodialog::onAudioDeviceChanged);

        if (n > 0)
            onAudioDeviceChanged(0);
    }
    else
    {
        ui->labelAudioInfo->setText(tr("No audio device"));
    }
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

void inputinfodialog::onAudioDeviceChanged(int index)
{
    if (index < 0 || index >= (int)audioDevices_.size())
        return;

    const auto &d = audioDevices_[index];

    QString ch =
        (d.channels == 1) ? "Mono" : (d.channels == 2) ? "Stereo"
                                                       : QString("%1 ch").arg(d.channels);

    QString depth =
        d.is_float ? "32-bit float"
                   : QString("%1-bit").arg(d.bits_per_sample);

    QString text = QString("%1, %2 Hz, %3")
                       .arg(ch)
                       .arg(d.sample_rate)
                       .arg(depth);

    emit audioDeviceSelected(QString::fromUtf8(d.id));
    qDebug() << "[AudioSelect] emit id=" << QString::fromUtf8(d.id)
             << " name=" << QString::fromUtf8(d.name);

    ui->labelAudioInfo->setText(text);
}
