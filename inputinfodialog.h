#ifndef INPUTINFODIALOG_H
#define INPUTINFODIALOG_H

#include <QDialog>

struct gcap_audio_device_t;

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

signals:
    // Selected WASAPI endpoint id (UTF-8). Empty string means "system default".
    void audioDeviceSelected(const QString &deviceIdUtf8);

private slots:
    void onAudioDeviceChanged(int index);

private:
    Ui::inputinfodialog *ui;
    std::vector<gcap_audio_device_t> audioDevices_;
};

#endif // INPUTINFODIALOG_H
