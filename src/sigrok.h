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

#ifndef SIGROK_H
#define SIGROK_H

#include <QObject>

#include <libsigrok/libsigrok.h>
#include <QQueue>
#include <QElapsedTimer>
#include <QStringList>
#include <QHash>

#include "device.h"
#include "config.h"
#include "channel.h"
#include "driver.h"


class SrDevice;
class SrDriver;
class DigitalChannel;




class Sigrok : public Driver
{
    Q_OBJECT

public:

signals:


public:
    struct sr_context *m_srCtx;
    QVector<SrDriver*> m_drivers;

public:
    explicit Sigrok(QObject *parent = nullptr);
    virtual ~Sigrok();


    QStringList getDriverList();


    static QString getSamplerateString(uint64_t samplerate)
    {
        char *name = sr_samplerate_string(samplerate);
        QString str(name);
        g_free(name);
        return str;
    }


    QVector<Device*> getDevices();

public:


};



class SrDevice : public Device
{
    Q_OBJECT

public:



    struct SrChannel : Device::Channel
    {
    public:
        SrChannel(struct sr_channel *ch)
            : m_ch(ch)
        {

        }
        virtual ~SrChannel(){}
        int getChannelIndex() const { return m_ch->index; }
        struct sr_channel *m_ch;
    };



public:

    SrDevice(Sigrok *sr, SrDriver *drv);
    ~SrDevice();
    QString getModelName();
    void open();
    void close();

    int start();
    void sendStop();
    bool isRunning();
    void sendStart();

    ChannelType getChannelType(int chIdx);
    QString getChannelName(int chIdx);
    Channel* getChannelByName(QString name);
    QString getChannelUnit(int chIdx);


    uint64_t getSampleRate();
    void setSampleRate(uint64_t sampleRate);
    void setMaxSamples(uint64_t maxSamples);

    QVector<uint64_t> getSupportedSampleRates();
    uint64_t minSampleRate() { return m_sampleRates[0]; }
    uint64_t maxSampleRate() { return m_sampleRates[1]; }
    uint64_t sampleRateSteps() { return m_sampleRates[2]; }


    void disableAllChannels();
    QVector<int> getEnabledChannels();
    QVector<int> getEnabledDigChannels();
    QVector<int> getEnabledAnalogChannels();
    void enableChannel(int index, bool enable);
    int getChannelCount() const { return m_allChannels.size(); }
    void dumpChannelInfo();
    bool isChannelEnabled(int index);

    static void callbackSessionStopped(void *data);
    void onSessionStopped();



    void onDataFeed(const struct sr_datafeed_packet *packet);

    QStringList getTriggerTypes();
    void setTriggerMode(bool enable) { m_triggerMode = enable; }
    bool isTriggerMode() { return m_triggerMode; }
    void clearTriggerConfig();
    void setTriggerConfig(int channel, TriggerTypes trigger);
    bool isTriggered() const { return m_triggered; }
    void setAfterTime(double t);
    void forceTrigger();

    QVector<Device::Channel*> getEnabledDigChannelInfo();
    QVector<Device::Channel*> getEnabledAnalogChannelInfo();


private:
    void _getChannelInfo();

    static void callbackDataFeed(const struct sr_dev_inst *sdi,
                                        const struct sr_datafeed_packet *packet, void *cb_data);


    void triggerCheck(int bitIdx);

    Channel *_getChannel(struct sr_channel *ch) { return m_channelLookup[ch]; }


public:
    struct sr_dev_inst *m_sdi;
    bool m_isOpened;
    Sigrok *m_sr;
    struct sr_session *m_session;
    SrDriver *m_drv;

    QHash<sr_channel*, SrChannel*> m_channelLookup;
    QVector<SrChannel*> m_allChannels;
    QVector<SrChannel*> m_enabledDigChannels;
    QVector<SrChannel*> m_enabledAnalogChannels;

    QVector<uint64_t> m_sampleRates;


    bool m_lastData[MAX_DEVICE_CHANNELS];
    BinBuffer m_buffers[MAX_DEVICE_CHANNELS];
    QElapsedTimer m_lastSendTime;
    QElapsedTimer m_lastNewDataSignal;
    bool m_triggered;           //!< True if triggered.
    bool m_triggerMode;         //!< True if trigger mode otherwise stream mode
    double m_triggerExtraTime;  //!< Time to continue after a trigger has been triggered.
    int m_samplesLeftToSample;  //!< Number of samples to get before stopping (-1=do not stop)
};




class SrDriver
{
public:
    struct sr_dev_driver *m_driver;         // The sigrok driver handle
    GSList *m_devices;
    QVector<SrDevice*> m_devList;           // List of found devices
    Sigrok *m_sr;
public:

    SrDriver(Sigrok *sr);
    ~SrDriver();

    QString getName();

    void scan();

};





#endif // SIGROK_H
