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

#include "deviceconfigdialog.h"
#include "ui_deviceconfigdialog.h"

#include <QComboBox>
#include <QCheckBox>

#include "config.h"
#include "util.h"


DeviceConfigDialog::DeviceConfigDialog(QWidget *parent, Sigrok *sr)
    : QDialog(parent)
    ,m_ui(new Ui::DeviceConfig)
    ,m_sr(sr)
{
    m_ui->setupUi(this);

    fillInUi();


}


void DeviceConfigDialog::fillInUi()
{
    m_groupBoxLayout = new QGridLayout(m_ui->groupBox_channels);
    m_groupBoxLayout->setContentsMargins(0, 0, 0, 0);
    m_groupBoxLayout->setSpacing(0);

    // Fill in the devices
    QVector<SrDevice*> devices = m_sr->getDevices();
    for(int i = 0;i < devices.size();i++)
    {
        SrDevice*device = devices[i];
        m_ui->comboBox_device->addItem(device->getModelName(), QVariant(i));
    }



    connect(m_ui->comboBox_device,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
           this,
            &DeviceConfigDialog::onDeviceComboChanged);


    connect(m_ui->pushButton_selectAllDig, &QPushButton::clicked, this, &DeviceConfigDialog::onSelectAllDig);
    connect(m_ui->pushButton_selectAllAna, &QPushButton::clicked, this, &DeviceConfigDialog::onSelectAllAna);
    connect(m_ui->pushButton_selectNone, &QPushButton::clicked, this, &DeviceConfigDialog::onSelectNoChannels);

    onDeviceComboChanged(0);
}


void DeviceConfigDialog::onSelectAllDig()
{
    Qt::CheckState wantedState = Qt::PartiallyChecked;
    for(ChannelInfo &chInfo : m_channelInfo)
    {
        if(chInfo.m_isDigitalChannel)
        {
            if(wantedState == Qt::PartiallyChecked)
            {
                if(chInfo.m_checkbox->checkState() == Qt::Checked)
                    wantedState = Qt::Unchecked;
                else
                    wantedState = Qt::Checked;
            }

                chInfo.m_checkbox->setCheckState(wantedState);

        }
    }
}


void DeviceConfigDialog::onSelectAllAna()
{
    Qt::CheckState wantedState = Qt::PartiallyChecked;
    for(ChannelInfo &chInfo : m_channelInfo)
    {
        if(!chInfo.m_isDigitalChannel)
        {
            if(wantedState == Qt::PartiallyChecked)
            {
                if(chInfo.m_checkbox->checkState() == Qt::Checked)
                    wantedState = Qt::Unchecked;
                else
                    wantedState = Qt::Checked;
            }

            chInfo.m_checkbox->setCheckState(wantedState);

        }
    }
}


void DeviceConfigDialog::onSelectNoChannels()
{

    for(ChannelInfo &chInfo : m_channelInfo)
    {
            chInfo.m_checkbox->setCheckState(Qt::Unchecked);
    }
}



uint64_t DeviceConfigDialog::getSelectedSampleRate()
{
    return m_ui->comboBox_sampleRate->currentData().toULongLong();
}



/**
 * @brief Called when user selects a device in the QComboBox.
 */
void DeviceConfigDialog::onDeviceComboChanged(int index)
{
    Q_UNUSED(index);

//
    QLayout *layout = m_groupBoxLayout->layout();
    while (layout->count() > 0)
    {
        QLayoutItem *item = layout->takeAt(0);
        delete item->widget();
        delete item;
    }
    m_channelInfo.clear();


    SrDevice *device = getDevice();
    QCheckBox *firstDigitalChannel = nullptr;
    if(device)
    {
        device->open();

        int digiChannels = 0;
        int anaChannels = 0;
        for(int chIdx = 0;chIdx < device->getChannelCount();chIdx++)
        {

            SrDevice::ChannelType chType = device->getChannelType(chIdx);
            QCheckBox *checkBox = new QCheckBox(device->getChannelName(chIdx));
            if(chType == SrDevice::CT_DIGITAL)
            {
                m_groupBoxLayout->addWidget(checkBox, digiChannels++,0);
            }
            else
            {
                m_groupBoxLayout->addWidget(checkBox, anaChannels++,1);
            }
            ChannelInfo chInfo;
            chInfo.m_idx = chIdx;
            chInfo.m_checkbox = checkBox;
            chInfo.m_isDigitalChannel = (chType == SrDevice::CT_DIGITAL) ? true : false;
            m_channelInfo[checkBox] = chInfo;
            if(chInfo.m_isDigitalChannel && firstDigitalChannel == nullptr)
                firstDigitalChannel= checkBox;
        }


    if(firstDigitalChannel)
            firstDigitalChannel->setCheckState(Qt::Checked);


    // Fill in the sample rates
    QVector<uint64_t> sampleRates = device->getSupportedSampleRates();
    m_ui->comboBox_sampleRate->clear();
    int defaultSampleRateIdx = -1;
    for(uint64_t sampleRate : sampleRates)
    {
        m_ui->comboBox_sampleRate->addItem(sampleRateToText(sampleRate), QVariant((qulonglong)sampleRate));
        if(sampleRate >= DEFAULT_SAMPLERATE && defaultSampleRateIdx == -1)
            defaultSampleRateIdx = m_ui->comboBox_sampleRate->count()-1;;
    }
    if(defaultSampleRateIdx != -1)
        m_ui->comboBox_sampleRate->setCurrentIndex(defaultSampleRateIdx);
    }

}

QVector<int> DeviceConfigDialog::getEnabledChannels()
{
    QVector<int> idList;
    for(ChannelInfo &chInfo : m_channelInfo)
    {
        if(chInfo.m_checkbox->checkState() == Qt::Checked)
            idList += chInfo.m_idx;
        }
    return idList;
}


void DeviceConfigDialog::setSelectedSampleRate(uint64_t sps)
{
    QComboBox *comboBox = m_ui->comboBox_sampleRate;

    int idx = comboBox->findData(QVariant((qulonglong)sps));
    if(idx != -1)
        comboBox->setCurrentIndex(idx);
}


void DeviceConfigDialog::setEnabledChannels(QVector<int> channels)
{
    for(ChannelInfo &chInfo : m_channelInfo)
    {
        if(channels.indexOf(chInfo.m_idx) == -1)
            chInfo.m_checkbox->setCheckState(Qt::Unchecked);
        else
            chInfo.m_checkbox->setCheckState(Qt::Checked);


    }
}



void DeviceConfigDialog::selectDevice(SrDevice *dev)
{
    // Find the index of the device
    QVector<SrDevice*> devices = m_sr->getDevices();
    int idx = devices.indexOf(dev);
    if(idx < 0)
        return;

    // find the item in the combobox
    QComboBox *comboBox = m_ui->comboBox_device;
    QVariant targetValue(idx);
    int index = comboBox->findData(targetValue);
    if (index >= 0) {
        comboBox->setCurrentIndex(index);
    }
}


SrDevice *DeviceConfigDialog::getDevice()
{
    QComboBox *comboBox = m_ui->comboBox_device;
    int idx = -1;
    if(comboBox->currentIndex() != -1)
        idx = m_ui->comboBox_device->currentData().toInt();
    QVector<SrDevice*> devices = m_sr->getDevices();
    if(0 <= idx && idx < devices.size())
        return devices[idx];
    return nullptr;
}


DeviceConfigDialog::~DeviceConfigDialog()
{
    delete m_ui;
}
