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

#ifndef DEVICE_H
#define DEVICE_H

#include <QObject>
#include "channel.h"


class Device : public QObject
{
    Q_OBJECT
public:
    enum TriggerTypes
    {
        NO_TRIGGER = 0,
        RISING_EDGE,
        FALLING_EDGE,
        LOW,
        HIGH
    };

    enum ChannelType
    {
        CT_ANALOG = 1,
        CT_DIGITAL

    };
    struct Channel
    {
    public:
        Channel() :
            m_triggerType(NO_TRIGGER)
            ,m_analogChannel(nullptr)
            ,m_diCh(nullptr)
        {}
        virtual ~Channel(){}

        QString getChannelUnit() const { return m_unit; }

        virtual int getChannelIndex() const = 0;
    public:

        TriggerTypes m_triggerType;
        bool m_isEnabled;
        QString m_unit; // Type of measurement unit (Eg: "V", "I", "C")

        AnalogChannel *m_analogChannel;
        DigitalChannel *m_diCh;


    };
public:
    explicit Device(QObject *parent = nullptr);


    virtual QString getModelName() = 0;
    virtual void open()  = 0;
    virtual void close()  = 0;

    virtual int start()  = 0;
    virtual void sendStop()  = 0;
    virtual bool isRunning()  = 0;
    virtual void sendStart()  = 0;

    virtual ChannelType getChannelType(int chIdx)  = 0;
    virtual QString getChannelName(int chIdx)  = 0;
    virtual QString getChannelUnit(int chIdx)  = 0;


    virtual uint64_t getSampleRate()  = 0;
    virtual void setSampleRate(uint64_t sampleRate)  = 0;
    virtual void setMaxSamples(uint64_t maxSamples)  = 0;

    virtual QVector<uint64_t> getSupportedSampleRates()  = 0;
    virtual uint64_t minSampleRate()   = 0;
    virtual uint64_t maxSampleRate()   = 0;
    virtual uint64_t sampleRateSteps()   = 0;


    virtual void disableAllChannels()  = 0;
    virtual QVector<int> getEnabledChannels()  = 0;
    virtual QVector<int> getEnabledDigChannels()  = 0;
    virtual QVector<int> getEnabledAnalogChannels()  = 0;
    virtual void enableChannel(int index, bool enable)  = 0;
    virtual int getChannelCount() const  = 0;
    virtual void dumpChannelInfo()  = 0;
    virtual bool isChannelEnabled(int index)  = 0;


    virtual QStringList getTriggerTypes()  = 0;
    virtual void setTriggerMode(bool enable)   = 0;
    virtual bool isTriggerMode()   = 0;
    virtual void clearTriggerConfig()  = 0;
    virtual void setTriggerConfig(int channel, TriggerTypes trigger)  = 0;
    virtual bool isTriggered() const  = 0;

    virtual void setAfterTime(double t) = 0;
    virtual void forceTrigger() = 0;

    virtual QVector<Channel*> getEnabledDigChannelInfo() = 0;
    virtual QVector<Channel*> getEnabledAnalogChannelInfo() = 0;

signals:
    //void onNewData();
    void onStateChanged();
    void onTriggered();

};

#endif // DEVICE_H
