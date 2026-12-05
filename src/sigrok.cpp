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

//#define ENABLE_DEBUGMSG

#include "sigrok.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <libsigrok/libsigrok.h>
#include <assert.h>

#include <stdexcept>

#include <QVector>
#include <QStringList>

#include "log.h"


//#define MEASURE_PERF


static int g_cnt = 0;



const char *timevalToString(struct timeval tv, char *buff, int buffLength)
{

    // Convert to local time (or gmtime for UTC)
    time_t sec = tv.tv_sec;
    struct tm* tm_info = localtime(&sec);
    if (tm_info == NULL) {
        errorMsg("localtime failed");
        // Handle error (e.g., invalid time_t)
        return "?";
    }

    // Format into string
    const char* format = "%Y-%m-%d %H:%M:%S"; // e.g., "2024-05-20 14:30:45"
    size_t bytes_written = strftime(buff, buffLength, format, tm_info);
    if (bytes_written == 0) {
        errorMsg( "strftime failed (buffer too small or invalid format)");
        // Handle error
        return "?";
    }

    sprintf(buff+strlen(buff), ".%06lld", (long long int)tv.tv_usec);

    return buff;
}




Sigrok::Sigrok(QObject *parent)
    : Driver{parent}
{
    debugMsg("    Sigrok()");
    m_srCtx = nullptr;
    //Init
    int ret;
    if ((ret = sr_init(&m_srCtx)) != SR_OK) {
        errorMsg("Error initializing libsigrok (%s): %s.",
               sr_strerror_name(ret), sr_strerror(ret));
        throw std::runtime_error("Error");
    }
    //sr_log_loglevel_set(SR_LOG_SPEW);

    struct sr_dev_driver **drivers = sr_driver_list(m_srCtx);
    for (int i = 0; drivers[i]; i++)
    {
        //if(strcmp(drivers[i]->name,"demo") != 0)
        //    continue;
        SrDriver *driver = new SrDriver(this);
        driver->m_driver = drivers[i];

        debugMsg("Scanning using driver:%s", drivers[i]->name);

        // Init driver
        ret = sr_driver_init(m_srCtx,driver->m_driver);
        if(ret)
        {
            errorMsg( "Unable to init driver");
        }
        else
        {

            driver->scan();

        }

        m_drivers += driver;


    }

}

Sigrok::~Sigrok()
{
    debugMsg("     ~Sigrok()");

    for(SrDriver *driver : m_drivers)
    {
        delete driver;
    }
    int ret;
    if ((ret = sr_exit(m_srCtx)) != SR_OK)
    {
        errorMsg("Error shutting down libsigrok (%s): %s.",
               sr_strerror_name(ret), sr_strerror(ret));
    }

}


QStringList Sigrok::getDriverList()
{
    QStringList list;
    for(SrDriver *drv : m_drivers)
        list += drv->getName();

    return list;
}





QVector<Device*> Sigrok::getDevices()
{
    QVector<Device*> devList;
    for(SrDriver *drv : m_drivers)
    {
        for(SrDevice *dev : drv->m_devList)
            devList += dev;
        ;
    }

    return devList;
}


//-----------------------------------------------
//
//
//
//
//-----------------------------------------------



SrDevice::SrDevice(Sigrok *sr, SrDriver *drv)
    : Device(nullptr)
    ,m_sdi(nullptr)
    ,m_isOpened(false)
    ,m_sr(sr)
    ,m_session(nullptr)
    ,m_drv(drv)
    ,m_triggered(false)
    ,m_triggerExtraTime(0.0)
    ,m_samplesLeftToSample(-1)
{
    m_triggerMode = false;

    m_lastSendTime.start();
    m_lastNewDataSignal.start();
}



SrDevice::~SrDevice()
{

    for(SrChannel *ch : m_allChannels)
    {
        delete ch;

    }

    close();
}

QString SrDevice::getModelName()
{
    return QString(sr_dev_inst_model_get(m_sdi));
}


void SrDevice::open()
{
    if(m_isOpened)
        return;

    sr_dev_open(m_sdi);
    m_isOpened = true;

    _getChannelInfo();


}

void SrDevice::close()
{
    if(m_session)
    {
        sr_session_stop(m_session);
    }

    if(m_isOpened)
    {
        sr_dev_close(m_sdi);
        m_isOpened = false;
    }
}


QVector<uint64_t> SrDevice::getSupportedSampleRates()
{
    QVector<uint64_t> list;
    GVariant *gvar_list = nullptr;
    QString typeName;
    if (sr_config_list(m_drv->m_driver, m_sdi, NULL, SR_CONF_SAMPLERATE, &gvar_list) == SR_OK)
    {
        //const char *name2 = g_variant_get_type_string(gvar_list);


        // Sigrok returns samplerates as a "list of uint64" or a "tuple of ranges"
        if (g_variant_is_of_type(gvar_list, G_VARIANT_TYPE_VARDICT))
        {
            // A discrete list of rates
            GVariantIter iter;
            g_variant_iter_init(&iter, gvar_list);
            //infoMsg("Supported discrete rates:");
            char *key;
            GVariant *value;
            while (g_variant_iter_loop(&iter, "{sv}", &key,&value))
            {
                typeName = key;
                const uint64_t *rates;
                gsize n_elements;
                // Extract the raw C array directly
                //  GVariant *array_v = g_variant_get_variant(value);
                rates = (const uint64_t *)g_variant_get_fixed_array(value, &n_elements, sizeof(uint64_t));

                for (gsize i = 0; i < n_elements; i++) {
                    list += rates[i];
                }

            }
        }


        g_variant_unref(gvar_list);
    }

    if(typeName == "samplerate-steps")
    {
        uint64_t minSps = list[0];
        uint64_t maxSps = list[1];
        uint64_t stepSps = list[2];

        list.clear();
        uint64_t sps = std::max(stepSps,minSps);
        for(int i = 0;sps <= maxSps;i++)
        {
            list += sps;
            switch(i%3)
            {
            case 0: sps *= 2;break;
            case 1: sps = sps*2 + sps/2;break;
            case 2: sps *= 2;break;
            default:assert(0);break;
            }
        }

    }
    else if(typeName == "samplerates")
    {
    }

#ifdef ENABLE_DEBUGMSG
    for(uint64_t r : list)
    {
        debugMsg("  %s: %lu", qPrintable(typeName), r);
    }
#endif
    return list;
}


void SrDevice::setMaxSamples(uint64_t maxSamples)
{
   GVariant * gvar = g_variant_new_uint64(maxSamples);
    if (sr_dev_config_capabilities_list(m_sdi, nullptr, SR_CONF_LIMIT_SAMPLES) & SR_CONF_SET)
    {
        if(sr_config_set(m_sdi, nullptr, SR_CONF_LIMIT_SAMPLES, gvar) != SR_OK)
        {
            errorMsg("Failed to set max samples");
        }
    }

}



/**
 * @brief Returns the sample rate.
 * @return The samplerate in samples per second
 */
uint64_t SrDevice::getSampleRate()
{
    // Create a Glib Variant to hold the 64-bit integer
    GVariant *gvar = nullptr;
    uint64_t samplerate = 0;

    // Apply the config to the device instance (sdi)
    if (sr_config_get(m_drv->m_driver, m_sdi, NULL, SR_CONF_SAMPLERATE, &gvar) != SR_OK)
    {
        errorMsg( "Failed to get sample rate");
    }
    else
    {
        //infoMsg("Sample rate is %s", qPrintable(Sigrok::getSamplerateString(samplerate)));
        samplerate = g_variant_get_uint64(gvar);
        g_variant_unref(gvar);
    }
    return samplerate;
}




/**
 * @brief Sets the sample rate.
 * @param sampleRate   The samplerate in samples per second
 */
void SrDevice::setSampleRate(uint64_t sampleRate)
{
    uint64_t samplerate = sampleRate; //SR_MHZ(20); // Set to 20 MHz

    // Create a Glib Variant to hold the 64-bit integer
    GVariant *gvar = g_variant_new_uint64(samplerate);

    // Apply the config to the device instance (sdi)
    if (sr_config_set(m_sdi, NULL, SR_CONF_SAMPLERATE, gvar) != SR_OK)
    {
        errorMsg( "Failed to set sample rate to %lu Hz", samplerate);
    }
    else
    {
        infoMsg("Sample rate set to %s", qPrintable(Sigrok::getSamplerateString(samplerate)));
    }
}

void SrDevice::disableAllChannels()
{
    bool enable = false;
    m_enabledDigChannels.clear();
    m_enabledAnalogChannels.clear();
    for(SrChannel* ch : m_allChannels)
    {
        ch->m_isEnabled = enable;
        sr_dev_channel_enable(ch->m_ch, enable);
    }
}

QVector<int> SrDevice::getEnabledChannels()
{
    QVector<int> channels;
    channels = getEnabledDigChannels();
    channels += getEnabledAnalogChannels();
    return channels;
}


QVector<int> SrDevice::getEnabledDigChannels()
{
    QVector<int> channels;
    for(SrChannel* ch :  m_enabledDigChannels)
    {
        channels += ch->getChannelIndex();
    }
    return channels;
}


QVector<int> SrDevice::getEnabledAnalogChannels()
{
    QVector<int> channels;
    for(SrChannel* ch :  m_enabledAnalogChannels)
    {
        channels += ch->getChannelIndex();
    }
    return channels;
}

bool SrDevice::isChannelEnabled(int chIdx)
{
    assert(0 <= chIdx && chIdx < m_allChannels.size());
    Channel* ch = m_allChannels[chIdx];
    return ch->m_isEnabled;
}

void SrDevice::enableChannel(int chIdx, bool enable)
{
    assert(0 <= chIdx && chIdx < m_allChannels.size());
    SrChannel* ch = m_allChannels[chIdx];
    ch->m_isEnabled = enable;

    assert(ch->m_ch->type == SR_CHANNEL_ANALOG || ch->m_ch->type == SR_CHANNEL_LOGIC);
    QVector<SrChannel*> *enabledChannelList = nullptr;
    if(ch->m_ch->type == SR_CHANNEL_ANALOG)
        enabledChannelList = &m_enabledAnalogChannels;
    else
        enabledChannelList = &m_enabledDigChannels;

    if(!enabledChannelList->contains(ch) && enable)
        enabledChannelList->append(ch);
    if(enabledChannelList->contains(ch) && !enable)
        enabledChannelList->removeAll(ch);



    sr_dev_channel_enable(ch->m_ch, enable);

}



SrDevice::ChannelType SrDevice::getChannelType(int chIdx)
{
    const sr_channel *ch  = m_allChannels[chIdx]->m_ch;
    return (SrDevice::ChannelType)((ch->type == SR_CHANNEL_ANALOG) ? CT_ANALOG : CT_DIGITAL);
}



QString SrDevice::getChannelName(int chIdx)
{
    const sr_channel *ch  = m_allChannels[chIdx]->m_ch;
    return ch->name;
}

QString SrDevice::getChannelUnit(int chIdx)
{
    return m_allChannels[chIdx]->m_unit;
}



SrDevice::Channel* SrDevice::getChannelByName(QString name)
{
    for(int idx = 0;idx < m_allChannels.size();idx++)
    {
        Channel *channel = m_allChannels[idx];
        if(getChannelName(idx) == name)
            return channel;
    }
    return nullptr;
}




void SrDevice::_getChannelInfo()
{
    assert(m_allChannels.isEmpty());
    m_allChannels.clear();
    m_channelLookup.clear();


    //
    for (GSList *list2 = sr_dev_inst_channels_get(m_sdi); list2; list2 = list2->next)
    {
        struct sr_channel *ch = (struct sr_channel*)list2->data;

        bool isAnalog = (ch->type == SR_CHANNEL_ANALOG) ? true : false;
        bool isLogic = (ch->type == SR_CHANNEL_LOGIC) ? true : false;


        // Find which channel group contains this channel
        struct sr_channel_group *chGrp = nullptr;
        for (GSList *l = sr_dev_inst_channel_groups_get(m_sdi); l; l = l->next)
        {
            struct sr_channel_group *group = (struct sr_channel_group *)l->data;
            if (g_slist_find(group->channels, ch))
            {
                chGrp = group;
                break;
            }
        }
        debugMsg("Found channel:'%s' (in group: '%s')", ch->name, chGrp ? chGrp->name : '?');

        // Query the measured quantity and unit configuration key
        sr_mq mq = SR_MQ_VOLTAGE;
        sr_mqflag mqflag = SR_MQFLAG_DC;
        if(isAnalog && chGrp)
        {
            GVariant *data = NULL;
            if (sr_config_get(m_drv->m_driver, m_sdi, chGrp, SR_CONF_MEASURED_QUANTITY, &data) == SR_OK)
            {
                uint32_t mq2 = mq;
                uint64_t mqflag2 = mqflag;
                // Unpack the GVariant tuple (enum sr_mq, enum sr_unit)
                g_variant_get(data, "(ut)", &mq2, &mqflag2);
                mq = (sr_mq)mq2;
                mqflag = (sr_mqflag )mqflag2;
                g_variant_unref(data);
            }
        }


        //
        if(isAnalog || isLogic)
        {
            // Add channel
            SrChannel *gch = new SrChannel(ch);
            switch(mq)
            {
            case SR_MQ_VOLTAGE: gch->m_unit = "V";break;
            case SR_MQ_CURRENT: gch->m_unit = "I";break;
            default:;break;
            }
            m_allChannels += gch;
            m_channelLookup[ch] = gch;
        }

    }



}

void SrDevice::dumpChannelInfo()
{
#ifdef ENABLE_DEBUGMSG
    for(int chIdx = 0;chIdx < m_allChannels.size();chIdx++)
    {
        struct sr_channel *ch = m_allChannels[chIdx]->m_ch;
        debugMsg("ch%-2d type:%-8s enabled:%s name:'%s'", chIdx, getChannelType(chIdx) == CT_DIGITAL ? "logic" : "analog", ch->enabled ? "enabled" : "disabled", ch->name);
    }
#endif

}

void SrDevice::setTriggerConfig(int chIdx, TriggerTypes trigger)
{
    assert(0 <= chIdx && chIdx < m_allChannels.size());
    m_allChannels[chIdx]->m_triggerType = trigger;
}


void SrDevice::clearTriggerConfig()
{
    for(Channel *ch : m_allChannels)
    {
        ch->m_triggerType = NO_TRIGGER;
    }
    m_triggered = false;
    m_samplesLeftToSample = -1;

}

QStringList SrDevice::getTriggerTypes()
{
    QStringList lst;
    for(int i = NO_TRIGGER;i < (int)HIGH;i++)
    {
        switch(i)
        {
        case NO_TRIGGER: lst.append("No trigger");break;
        case RISING_EDGE: lst.append("Rising edge");break;
        case FALLING_EDGE: lst.append("Falling edge");break;
        case LOW: lst.append("Low");break;
        case HIGH: lst.append("High");break;
        default:assert(0);break;
        }
    }
    return lst;
}

void SrDevice::callbackSessionStopped(void *data)
{
    SrDevice *device = (SrDevice *)data;
    device->onSessionStopped();

}

void SrDevice::onSessionStopped()
{
    for(int bitIdx = 0;bitIdx < m_enabledDigChannels.size();bitIdx++)
    {
        BinBuffer *channelBuffer = &(m_buffers[bitIdx]);
        BinBuffer copyBuffer;
        channelBuffer->swap(copyBuffer);
        m_enabledDigChannels[bitIdx]->m_diCh->append(copyBuffer);
    }
    //emit onNewData();

    sr_session_datafeed_callback_remove_all(m_session);
    sr_session_dev_remove_all(m_session);
    sr_session_destroy(m_session);
    m_session = nullptr;

    emit onStateChanged();

}


int SrDevice::start()
{
    m_samplesLeftToSample = -1;
    m_triggered = false;
    for(int chIdx = 0; chIdx < m_allChannels.size();chIdx++)
    {
        Channel *ch = m_allChannels[chIdx];
        if(ch->m_diCh)
            ch->m_diCh->setSampleRate(getSampleRate());
        else if(ch->m_analogChannel)
            ch->m_analogChannel->setSampleRate(getSampleRate());
        else
        {
            assert(!ch->m_isEnabled);
        }
    }

    //setSampleRate(1000);
    setMaxSamples(0x7fffffffffffffff);

    if(sr_session_new(m_sr->m_srCtx, &m_session) != SR_OK)
    {
        errorMsg("Failed to create session");
        return -1;
    }
    if(sr_session_dev_add(m_session, m_sdi) != SR_OK)
    {
        errorMsg("Failed to add device");
        return -1;
    }
    sr_session_datafeed_callback_add(m_session, callbackDataFeed, this);
    sr_session_stopped_callback_set(m_session, callbackSessionStopped, this);



    // Start capture
    infoMsg("Starting capture...");
    if (sr_session_start(m_session) != SR_OK)
    {
        errorMsg("Failed to start capture");

        onSessionStopped();

         //sr_session_run(m_session); // Blocks
    }
    else
    {
        emit onStateChanged();
    }
    return 0;
}

void SrDevice::sendStop()
{
    if(m_session)
    {
        infoMsg("Stopping capture");
        sr_session_stop(m_session);
    }
}

void SrDevice::sendStart()
{
    // TODO!
    start();
}



bool SrDevice::isRunning()
{
    return m_session == nullptr ? false : true;
}



void SrDevice::callbackDataFeed(const struct sr_dev_inst *sdi,
                                     const struct sr_datafeed_packet *packet, void *cb_data)
{
    Q_UNUSED(sdi);
    SrDevice *dev = (SrDevice *)cb_data;
    dev->onDataFeed(packet);
}



void SrDevice::triggerCheck(int bitIdx)
{
    Channel *ch = m_enabledDigChannels[bitIdx];
    TriggerTypes triggerType = ch->m_triggerType;
    BinBuffer &buff = m_buffers[bitIdx];

    //
    if(triggerType != NO_TRIGGER  && m_triggered == false)
    {
        bool v  = false;
        bool triggered = false;
        bool lastV = m_lastData[bitIdx];
        for(int i = 0;i < (int)buff.getSampleCount();i++)
        {
            v = buff.getAt(i);
            switch(triggerType)
            {
            case NO_TRIGGER: assert(0);break;
            case RISING_EDGE:
            case FALLING_EDGE:
            case LOW:
            case HIGH:
            {
                if(lastV == false && v == true)
                    triggered = true;
            }
            default:break;
            }
            lastV = v;
        }

        m_lastData[bitIdx] = lastV;
        if(triggered)
        {
            forceTrigger();
           // m_trigger[bitIdx] = NO_TRIGGER;
        }

    }
}

QVector<Device::Channel*> SrDevice::getEnabledDigChannelInfo()
{
    QVector<Device::Channel*> list;
    for(auto *ch : m_enabledDigChannels)
        list += ch;
    return list;
}


QVector<Device::Channel*> SrDevice::getEnabledAnalogChannelInfo()
{
    QVector<Device::Channel*> list;
    for(auto *ch : m_enabledAnalogChannels)
        list += ch;
    return list;
}

void SrDevice::forceTrigger()
{
    if(m_samplesLeftToSample == -1)
    {
        m_samplesLeftToSample = m_triggerExtraTime*getSampleRate();
        assert(m_triggered == false);
    }
    else
    {
        assert(m_triggered == true);
    }
    m_triggered = true;
    emit onTriggered();

}

void SrDevice::setAfterTime(double t)
{
    m_triggerExtraTime = t;
}


/**
 * @brief Converts a channel in a sigrok sample buffer to a RLE encoded buffer.
 * @param logic         The buffer to extract from
 * @param bitIdx        The channel to extract (0=first channel, 1=second channel)
 * @param rleBuff       Pointer to where to place the RLE encoded data.
 * @return Number of bytes in the RLE buffer.
 */
static int fromRawBufferToRleBuffer(const struct sr_datafeed_logic *logic, int bitIdx, uint8_t *rleBuff)
{
    const uint8_t *raw = (const uint8_t*)logic->data;
    const int rawLen = (int)logic->length;
    int unitsize = logic->unitsize;
    int sampleCount = rawLen / unitsize;

    int byte_offset = (bitIdx)/8;
    int bitIdx2 = bitIdx%8;
    const uint8_t *samplePtr = raw+byte_offset;
    char prevV = (*samplePtr) & (1<<bitIdx2);
    samplePtr += unitsize;
    int len = 1;
    char v;
    uint8_t *rleOutPtr = rleBuff;

    if(prevV)
        *(rleOutPtr++) = 0;

    const uint8_t *endSamplePtr = samplePtr+(unitsize*(sampleCount-1));
    while(samplePtr != endSamplePtr)
    {
        v = (*samplePtr) & (1<<bitIdx2);
        samplePtr += unitsize;
        if(v == prevV)
        {
            len++;
            if(len == 0xff)
            {
                *(rleOutPtr++) = 0xff;
                *(rleOutPtr++) = 0;
                len = 0;
            }
        }
        else
        {
            *(rleOutPtr++) = len;
            len = 1;
            prevV = v;
        }

    }
    *(rleOutPtr++) = len;

    return (int)(rleOutPtr-rleBuff);
}



/*
 * @brief Called every time a packet is received
 */
void SrDevice::onDataFeed(const struct sr_datafeed_packet *packet)
{
    switch (packet->type) {
    case SR_DF_LOGIC:
    {

        const struct sr_datafeed_logic *logic = (const struct sr_datafeed_logic*)packet->payload;
        //const char *raw = (const char*)logic->data;
        const int rawLen = (int)logic->length;
        int unitsize = logic->unitsize;
        int sampleCount = rawLen / unitsize;
#ifdef ENABLE_DEBUGMSG
        debugMsg("Received %d bytes of logic data (unitsize:%d bytes).", (int)logic->length, logic->unitsize);
        QString dataStr;
        for(int i = 0;i < 10;i++)
        {
            dataStr += QString::asprintf("%02X", raw[i]);
        }
        debugMsg("Data: %s", qPrintable(dataStr));
#endif

#ifdef MEASURE_PERF
        QElapsedTimer timer;
        timer.start();
#endif

        //uint8_t rleBuff[32*1024];
        uint8_t *rleBuff =  new uint8_t[sampleCount];


        bool flush = false;
        for(int bitIdx = 0;bitIdx < m_enabledDigChannels.size();bitIdx++)
        {
            BinBuffer *channelBuffer = &(m_buffers[bitIdx]);
            int rleBuffLen = fromRawBufferToRleBuffer(logic, bitIdx, rleBuff);
            channelBuffer->appendRleBuffer(rleBuff, rleBuffLen, sampleCount);
        }
        delete [] rleBuff;
        if(m_samplesLeftToSample > 0)
        {
            BinBuffer *channelBuffer = &(m_buffers[0]);
            assert(channelBuffer != nullptr);
            if(m_samplesLeftToSample <= (int)channelBuffer->getSampleCount())
                flush = true;
        }



        if(m_lastSendTime.elapsed() > 30 || flush)
        {
            for(int bitIdx = 0;bitIdx < m_enabledDigChannels.size();bitIdx++)
            {
                BinBuffer *channelBuffer = &(m_buffers[bitIdx]);
                if(bitIdx == 0 && m_samplesLeftToSample != -1)
                    m_samplesLeftToSample = std::max(0, (int)(m_samplesLeftToSample-channelBuffer->getSampleCount()));

                triggerCheck(bitIdx);

                RleBinBuffer copyBuffer;
                channelBuffer->swap(copyBuffer);
                m_enabledDigChannels[bitIdx]->m_diCh->append(copyBuffer);

            }
            m_lastSendTime.start();

            if(m_lastNewDataSignal.elapsed() > 30)
            {
                //emit onNewData();
                m_lastNewDataSignal.start();
            }
        }
        else
        {
#ifdef MEASURE_PERF
            static int dbg_i2 = 0;
            dbg_i2++;
            if(dbg_i2%400 == 0)
            {
                infoMsg("Took %d usec (%d samples) %.2f Msps x %d",
                        timer.nsecsElapsed()/1000L,
                        samples,
                        (1.e3 * (double)samples)/(double)timer.nsecsElapsed(),
                        m_enabledChannels.size());
            }
#endif
        }



        g_cnt++;


        if(m_samplesLeftToSample == 0)
        {
            debugMsg("Trying to stop");
            sr_session_stop(m_session);
        }



    }
    break;
    case SR_DF_END:
    {
        debugMsg("Capture finished.");
    };
        break;
    case  SR_DF_HEADER :
    {
#ifdef ENABLE_DEBUGMSG
        char buff1[267];
        const struct sr_datafeed_header *hdr = (const struct sr_datafeed_header*)packet->payload;
#endif
        debugMsg("feed_version:%d", hdr->feed_version);
        debugMsg("starttime:%s", timevalToString( hdr->starttime, buff1,sizeof(buff1)));

        debugMsg("Received Header");
    };break;
    case SR_DF_FRAME_BEGIN:
    {
        debugMsg("Received frame begin");
    };break;
    case SR_DF_FRAME_END:
    {
        debugMsg("Received frame end");
    };break;
    case  SR_DF_ANALOG:
    {
        const struct sr_datafeed_analog *analog;
        analog = (const struct sr_datafeed_analog *)packet->payload;

        debugMsg("Received %d analog samples.", analog->num_samples);

        // Determine number of channels and samples in this chunk
        int num_channels = g_slist_length(analog->meaning->channels);
        int num_samples = analog->num_samples; // Samples per channel
        int total_values = num_samples * num_channels;

        if (total_values != 0)
        {

            // Allocate buffer for converted float values
            float *float_buf = new float[total_values];
            float *ch_buf = new float[num_samples];

            // Convert raw binary ADC payload into scaled float values
            if (sr_analog_to_float(analog, float_buf) == SR_OK)
            {

                int ch_idx = 0;
                for (GSList *l = analog->meaning->channels; l; l = l->next)
                {
                    struct sr_channel *ch = (struct sr_channel *)l->data;
                    Channel *channelBuffer = _getChannel(ch);

                    // Iterate over samples and channels
                    // Values in float_buf are interleaved: (S0_C0, S0_C1, S1_C0, S1_C1, ...)
                    for (int s = 0; s < num_samples; s++)
                    {

                        float value = float_buf[s * num_channels + ch_idx];
                        ch_buf[s] = value;
                    }
                    channelBuffer->m_analogChannel->append(ch_buf, num_samples);

                    ch_idx++;
                }
            }
            delete [] ch_buf;
            delete [] float_buf;
        }



        g_slist_free((GSList*)analog->meaning->channels);

        if(m_lastNewDataSignal.elapsed() > 30)
        {
            //emit onNewData();
            m_lastNewDataSignal.start();
        }


    };break;
    default:
    {
        errorMsg("Unknown packet type:%d?", packet->type);
        assert(0);
    };break;
    }
}





//-----------------------------------------------
//
//
//
//
//-----------------------------------------------



SrDriver::SrDriver(Sigrok *sr)
    : m_sr(sr)
{
    m_devices = NULL;

}


SrDriver::~SrDriver()
{
    if(m_devices)
        g_slist_free(m_devices);
    for(SrDevice*dev : m_devList)
    {
        delete dev;
    }

}


/**
 * @brief Returns the name of the driver
 */
QString SrDriver::getName()
{
    return m_driver->name;
}


void SrDriver::scan()
{
    // remove last scan
    if(m_devices)
    {
        g_slist_free(m_devices);
        for(SrDevice*dev : m_devList)
        {
            delete dev;
        }
        m_devList.clear();
    }

    // Scan for devices
    //debugMsg("Doing scan");
    m_devices = sr_driver_scan(m_driver, NULL);
    if (!m_devices)
    {
        debugMsg("No device found");

        return ;
    }
    GSList *dev2 = m_devices;

    while(dev2)
    {

        SrDevice *dev = new SrDevice(m_sr, this);
        dev->m_sdi = (struct sr_dev_inst *)(dev2->data);
        m_devList.append(dev);

        infoMsg("Found device: %s", qPrintable(dev->getModelName()));

        dev2 = dev2->next;
    }


    // List all capabilites of the device
    GArray* list3 = sr_dev_options ( m_driver,
                                   m_devList[0]->m_sdi,
                                   nullptr);
    if(list3)
    {
        enum sr_configkey *values = (enum sr_configkey *)list3->data;

        for(int i = 0;i < (int)list3->len;i++)
        {
            enum sr_configkey v = values[i];

            const struct sr_key_info *kinfo = sr_key_info_get(SR_KEY_CONFIG, v);
            infoMsg("Capability: %s", kinfo->name);
        }
    }
    g_array_free(list3, true);
}



