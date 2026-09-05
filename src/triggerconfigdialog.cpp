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

#include "triggerconfigdialog.h"
#include "ui_triggerconfigdialog.h"

#include <QLabel>
#include <QComboBox>
#include <QStringList>


#include "settings.h"
#include "util.h"


TriggerDialog::TriggerDialog(SrDevice *device, QVector<Decoder*> *decoders, Session *session, QWidget *parent)
    : QDialog(parent)
    , m_ui(new Ui::TriggerDialog)
    ,m_decoders(decoders)
    ,m_session(session)
    ,m_device(device)
{
    Settings &cfg = Settings::getSettings();

    m_ui->setupUi(this);


    m_ui->lineEdit_triggAfter->setText("0.3s");
    m_ui->lineEdit_triggBefore->setText("0.1s");
    m_ui->lineEdit_maxMemory->setText(memorySizeToString(cfg.m_maxMemory));

    connect(m_ui->radioButton_triggerMode, &QRadioButton::clicked, this, &TriggerDialog::onTriggerModeEnable);
    connect(m_ui->radioButton_streamMode, &QRadioButton::clicked, this, &TriggerDialog::onStreamModeEnable);

    fillInUi();
    if(m_device->isTriggerMode())
        m_ui->radioButton_triggerMode->click();
    else
        m_ui->radioButton_streamMode->click();

}


void TriggerDialog::save()
{
    Settings &cfg = Settings::getSettings();

    // clear old trigger setting
    m_device->clearTriggerConfig();
    for(Decoder *decoder : *m_decoders)
    {
        decoder->clearTriggerConfig();
    }

    if(isTriggerMode())
    {
        // Enable trigger mode
        m_device->setTriggerMode(true);


        // Set channel trigger configuration
        QComboBox *comboBoxTriggerValue = m_ui->comboBox_triggerValue;
        QComboBox *comboBoxChannel = m_ui->comboBox_channel;
        int chIdx = comboBoxChannel->currentIndex();
        QVector<int> deviceChannelList = m_device->getEnabledDigChannels();
        if(chIdx < deviceChannelList.size())
        {
            int devChIdx = deviceChannelList[chIdx];
            m_device->setTriggerConfig(devChIdx, (SrDevice::TriggerTypes)comboBoxTriggerValue->currentIndex());
        }
        else
        {
            Decoder *decoder = (*m_decoders)[chIdx-deviceChannelList.size()];
            decoder->setTriggerConfig(comboBoxTriggerValue->currentText());
        }

        // Set time to continue after trigger
        double afterTime = stringToDeltaTime(m_ui->lineEdit_triggAfter->text());
        m_device->setAfterTime(afterTime);

    }
    else
    {
        m_device->setTriggerMode(false);
    }

    QString str = m_ui->lineEdit_maxMemory->text();
    size_t maxMem = stringToMemorySize(str);
    assert(maxMem > 0);
    maxMem = std::max((size_t)1024LL,maxMem);
    cfg.m_maxMemory = maxMem;

}


void TriggerDialog::onChannelSelectionChanged(int idx)
{
    QComboBox *comboBox= m_ui->comboBox_triggerValue;

    QVector<int> deviceChannelList = m_device->getEnabledDigChannels();
    comboBox->clear();
    if(idx < deviceChannelList.size())
    {

        QStringList triggerTypes = m_device->getTriggerTypes();
        for(int trigIdx = 0;trigIdx < triggerTypes.size();trigIdx++)
            comboBox->addItem(triggerTypes[trigIdx], QVariant(trigIdx));
        comboBox->setToolTip("");
        comboBox->setEditable(false);
    }
    else
    {
        Decoder *decoder = (*m_decoders)[idx-deviceChannelList.size()];

        comboBox->setEditable(true);
        comboBox->setToolTip(decoder->getTriggerTooltip());
    }

}



bool TriggerDialog::isTriggerMode()
{
    return m_ui->radioButton_triggerMode->isChecked() ? true : false;
}

void TriggerDialog::fillInUi()
{
    QComboBox *comboBox = m_ui->comboBox_channel;

    connect(comboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &TriggerDialog::onChannelSelectionChanged);

    // Fill in the devices
    QVector<int> deviceChannelList = m_device->getEnabledDigChannels();
    for(int i = 0;i < deviceChannelList.size();i++)
    {
        int channelIdx = deviceChannelList[i];
        QString channelName = m_device->getChannelName(channelIdx);
        comboBox->addItem(channelName, QVariant(i));
    }

    for(int i = 0;i < m_decoders->size();i++)
    {
        Decoder *decoder = (*m_decoders)[i];

        comboBox->addItem(decoder->getName(), QVariant(comboBox->count()));
    }



}



void TriggerDialog::onTriggerModeEnable(bool checked)
{
    Q_UNUSED(checked);
    _onStreamMode(false);
}

void TriggerDialog::onStreamModeEnable(bool checked)
{
    Q_UNUSED(checked);
    _onStreamMode(true);
}


void TriggerDialog::_onStreamMode(bool streamMode)
{

    m_ui->lineEdit_triggBefore->setEnabled(!streamMode);
    m_ui->lineEdit_triggAfter->setEnabled(!streamMode);
    m_ui->comboBox_channel->setEnabled(!streamMode);
    m_ui->comboBox_triggerValue->setEnabled(!streamMode);

    //m_ui->lineEdit_maxMemory->setEnabled(streamMode);



}


TriggerDialog::~TriggerDialog()
{
    delete m_ui;
    delete m_groupBoxLayout;

}
