#ifndef DEVICECONFIGDIALOG_H
#define DEVICECONFIGDIALOG_H

#include <QDialog>
#include <QGridLayout>
#include <QVector>
#include <QCheckBox>

#include "sigrok.h"

namespace Ui {
class DeviceConfig;
}

class DeviceConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DeviceConfigDialog(QWidget *parent,  Sigrok *sr);
    ~DeviceConfigDialog();
    SrDevice *getDevice();
    void selectDevice(SrDevice *dev);

    QVector<int> getEnabledChannels();
    void setEnabledChannels(QVector<int> channels);

    void setSelectedSampleRate(uint64_t sps);

    void fillInUi();
    void onSelectAllDig();
    void onSelectAllAna();
    void onSelectNoChannels();

    uint64_t getSelectedSampleRate();

public slots:
    void onDeviceComboChanged(int index);


private:
    Ui::DeviceConfig *m_ui;
    QGridLayout *m_groupBoxLayout;
    Sigrok *m_sr;

    struct ChannelInfo
    {
        QCheckBox *m_checkbox;
        int m_idx;
        bool m_isDigitalChannel;

    };
    QHash<QCheckBox*, ChannelInfo> m_channelInfo;
};

#endif // DEVICECONFIGDIALOG_H
