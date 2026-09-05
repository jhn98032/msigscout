/*
 * msigscout - 
 * Copyright (C) 2026 Johan Henriksson johan[a]dexar.se
 *
 * msigscout is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * msigscout is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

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
