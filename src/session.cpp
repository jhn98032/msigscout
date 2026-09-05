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

#include "session.h"

#include <mtreefile/mqtreefile.h>
#include <cmath>

#include "rle.h"
#include "decoder.h"
#include "log.h"

using namespace mtreefile;

enum
{
    SAMPLESFORMAT_DIG_CHAR = 0
    ,SAMPLESFORMAT_DIG_ALGO1 = 1
    ,SAMPLESFORMAT_DIG_ALGO2 = 2
    ,SAMPLESFORMAT_ANALOG_FLOAT = 3

};



Session::Session(QObject *parent)
    : QObject{parent}
    , m_streaming(false)
{


}


int64_t Session::getSampleCount(int channelIdx) const
{
    assert(isDigitalChannel(channelIdx));
    return m_channels[channelIdx]->getDigitalChannel()->getSampleCount();
}


int64_t Session::getSampleCount() const
{
    int64_t sampleCount = -1;
    for(int channelIdx = 0;channelIdx  < m_channels.size();channelIdx++)
    {
        if(sampleCount == -1)
            sampleCount = m_channels[channelIdx]->getSampleCount();
        else
            sampleCount = std::max(sampleCount, m_channels[channelIdx]->getSampleCount());
    }
    if(sampleCount == -1)
        return 0;
    return sampleCount;
}



void Session::trimLeft(MTime firstT)
{
    for(GenericChannel* ch : m_channels)
    {
        ch->trimLeft(firstT);
    }

    emit dataChanged();
}

void Session::trimRight(MTime lastT)
{
    for(GenericChannel* ch : m_channels)
    {
        ch->trimRight(lastT);
    }

    emit dataChanged();
}


MTime Session::getLastSampleT() const
{
    return getTotalDuration() + getFirstSampleT();
}


/**
 * @brief Returns time of the first sample
 */
MTime Session::getFirstSampleT() const
{
    MTime dt;
    bool isFirst = true;
    for(const GenericChannel *ch : m_channels)
    {
        {
            MTime t = ch->getFirstSampleT();
            if(isFirst)
            {
                isFirst = false;
                dt = t;
            }
            else
                dt = std::max(dt, t);
        }
    }
    return dt;
}


size_t Session::getTotalMemory() const
{
    size_t s = 0;
    for(GenericChannel *ch : m_channels)
    {
        s += ch->getTotalMemory();
    }
    return s;
}




MTime Session::getTotalDuration() const
{
    MTime dt;
    for(const GenericChannel *ch_ : m_channels)
    {
            dt = std::max(dt, ch_->getTotalDuration());
    }
    return dt;
}


/**
 * @brief Checks if a channel is a digital channel.
 * @return  true if it is a digital channel
 */
bool Session::isDigitalChannel(int channelIdx) const
{
    assert(0 <= channelIdx && channelIdx < m_channels.size());
    return m_channels[channelIdx]->getDigitalChannel() == nullptr ? false : true;
}


/**
 * @brief Checks if a channel is a analog channel.
 * @return  true if it is a analog channel
*/
bool Session::isAnalogChannel(int channelIdx) const
{
    assert(0 <= channelIdx && channelIdx < m_channels.size());
    return m_channels[channelIdx]->getAnalogChannel() == nullptr ? false : true;
}



/**
 * @brief Searches for change in value starting from position startSampleIdx.
 * @return The sample idx of the first sample with different value (or -1 if no found).
*/
int Session::findValueChange(int channelIdx, int64_t startSampleIdx, bool searchForward)
{
    assert(0 <= channelIdx && channelIdx < m_channels.size());
    DigitalChannel *ch = m_channels[channelIdx]->getDigitalChannel();
    assert(ch!=nullptr);
    return ch->findValueChange(startSampleIdx, searchForward);
}





int Session::load(mtreefile::MQTreeFile *file)
{
    removeAllChannels();

    int channelCount = file->getFieldS32("/channelCount");


    for(int chIdx = 0;chIdx < channelCount;chIdx++)
    {
        QString path = QString::asprintf("/ch%d", chIdx);
        QString channelName = file->getFieldString(path + "/name");
        if(channelName.isEmpty())
            continue;
        int64_t origoIdx = file->getFieldS64(path + "/origoIdx", 0LL);
        int version = file->getFieldS8(path + "/samplesFormat", SAMPLESFORMAT_DIG_CHAR);
        int64_t sampleRate = file->getFieldS64(path + "/sampleRate");

        GenericChannel *ch  = nullptr;
        DigitalChannel *diCh = nullptr;
        AnalogChannel *anCh = nullptr;
        if(version ==  SAMPLESFORMAT_ANALOG_FLOAT)
            ch = anCh = addAnalogChannel(channelName, origoIdx);
        else
            ch = diCh = addDigitalChannel(channelName, origoIdx);

        ch->setChannelLabel(file->getFieldString(path + "/label"));

        if(diCh)
            diCh->setSampleRate(sampleRate);
        else
            anCh->setSampleRate(sampleRate);
#ifndef NDEBUG
        int64_t sampleCount = file->getFieldS64(path + "/sampleCount");
#endif

        if(anCh)
            anCh->setUnit(file->getFieldString(path + "/unit", ""));

        // Get samples buffer
        char *v = nullptr;
        int vLength;
        file->getFieldBuffer(path + "/samples", &v, &vLength);
        infoMsg("%s loaded %d bytes",
                qPrintable(ch->getChannelName()), vLength);

        // Decode it
        if(version == SAMPLESFORMAT_DIG_CHAR)
        {
            for(int idx = 0;idx  < vLength;idx++)
            {
                diCh->appendSample(v[idx]);
            }
            assert(vLength == sampleCount);
        }
        else if(version == SAMPLESFORMAT_DIG_ALGO1)
        {
            QVector<uint8_t> rleBuffer(((const uint8_t*)v), (const uint8_t*)v+vLength);
            RleBinBuffer buffer;
            algo1_fromRle(rleBuffer, &buffer);

            HugeRleBinBuffer &hugeBuffer = diCh->getBuffer();
            hugeBuffer.clear();
            hugeBuffer.append(buffer);

        }
        else if(version == SAMPLESFORMAT_DIG_ALGO2)
        {
            QVector<uint8_t> rleBuffer(((const uint8_t*)v), (const uint8_t*)v+vLength);
            QVector<char> buffer;
            algo2_fromRle(rleBuffer, &buffer);

            for(int idx = 0;idx  < buffer.size();idx++)
            {
                diCh->appendSample(buffer[idx]);
            }

        }
        else if(version == SAMPLESFORMAT_ANALOG_FLOAT)
        {
                anCh->append((const float*)v, vLength/sizeof(float));

        }
        else
        {
            assert(0);
        }


    }

    return 0;
}


void Session::save(mtreefile::MQTreeFile *file)
{
    file->setFieldS32("/channelCount", m_channels.size());


    for(int chIdx = 0;chIdx < m_channels.size();chIdx++)
    {
        GenericChannel* gch = m_channels[chIdx];
        DigitalChannel *diCh = gch->getDigitalChannel();
        if(diCh)
        {
            QString path = QString::asprintf("/ch%d", chIdx);

            file->setFieldS64(path + "/origoIdx", diCh->getOrigoIdx());
            file->setFieldS64(path + "/sampleRate", diCh->getSampleRate());

            file->setFieldS64(path + "/sampleCount", diCh->getSampleCount());

            file->setFieldString(path + "/name", diCh->getChannelName());
            file->setFieldString(path + "/label", diCh->getChannelLabel());

            // Get samples
            RleBinBuffer rleBuff;
            HugeRleBinBuffer &hugeBuffer = diCh->getBuffer();
            for(int pageIdx = 0;pageIdx < hugeBuffer.getPageCount();pageIdx++)
            {
                RleBinBuffer *buff = hugeBuffer.toRleBinBuffer(pageIdx);
                rleBuff.append(*buff);
                delete buff;
            }
            assert(hugeBuffer.getSampleCount() == rleBuff.getSampleCount());



            QVector<uint8_t> rleBuffer;
            algo1_toRle(rleBuff, &rleBuffer);
            int inSize = rleBuff.getBytesUsed();
            infoMsg("%s RLE encoded from %d to %d bytes (%.1f%%)",
                    qPrintable(diCh->getChannelName()),
                    inSize, rleBuffer.size(),
                    (rleBuffer.size()*100.0)/inSize);
            file->setFieldS8(path + "/samplesFormat", SAMPLESFORMAT_DIG_ALGO1);
            file->setFieldBuffer(path + "/samples", rleBuffer.data(), rleBuffer.size()*sizeof(char));



        }
        AnalogChannel *anCh = gch->getAnalogChannel();
        if(anCh)
        {
            QString path = QString::asprintf("/ch%d", chIdx);

            file->setFieldString(path + "/unit", anCh->getUnit());
            file->setFieldS64(path + "/origoIdx", anCh->getOrigoIdx());
            file->setFieldDouble(path + "/origoT", anCh->getOrigoT().toSeconds());
            file->setFieldS64(path + "/sampleRate", anCh->getSampleRate());

            file->setFieldS64(path + "/sampleCount", anCh->getSampleCount());

            file->setFieldString(path + "/name", anCh->getChannelName());
            file->setFieldString(path + "/label", anCh->getChannelLabel());

            // Get samples
            QVector<float> buffer;
            for(int sampleIdx = 0;sampleIdx < anCh->getSampleCount();sampleIdx++)
            {
                buffer += anCh->getSample(sampleIdx);
            }


            int inSize = (buffer.size()/8);
            infoMsg("%s analog %d to %d bytes",
                    qPrintable(anCh->getChannelName()),
                    inSize, buffer.size());
            file->setFieldS8(path + "/samplesFormat", SAMPLESFORMAT_ANALOG_FLOAT);
            file->setFieldBuffer(path + "/samples", buffer.data(), buffer.size()*sizeof(float));

        }

    }

}





/**
 * @brief Remove all samples and channels.
 */
void Session::removeAllChannels()
{
    for(GenericChannel *gh : m_channels)
    {
        gh->clear();
    }
    m_channels.clear();
}

void Session::removeChannel(int idx)
{
    assert(0 <= idx && idx < m_channels.size());
    GenericChannel *gh  = m_channels[idx];
    m_channels.erase(m_channels.begin()+idx);
    gh->clear();
    delete gh;
}


/**
 * @brief Remove all samples.
 */
void Session::clearData()
{
    for(GenericChannel *gh : m_channels)
    {
        gh->clear();
    }
}





void Session::appendSample(DigitalChannel *ch, bool v)
{
    assert(ch != nullptr);
    ch->appendSample(v);
}

void Session::appendSample(int channelIdx, bool v)
{
    assert(0 <= channelIdx && channelIdx < 100);
    assert(isDigitalChannel(channelIdx));
    m_channels[channelIdx]->getDigitalChannel()->appendSample(v);
}



DigitalChannel *Session::addDigitalChannel(QString name, int64_t origoSampleIdx)
{
    DigitalChannel *ch = new DigitalChannel(origoSampleIdx);
    ch->setChannelName(name);
    ch->setChannelHeight(DEFAULT_DIGITAL_HEIGHT);

    m_channels.append(ch);
    return ch;
}


AnalogChannel *Session::addAnalogChannel(QString name, int64_t origoSampleIdx)
{
    AnalogChannel *ch = new AnalogChannel(origoSampleIdx);
    ch->setChannelName(name);
    ch->setChannelHeight(DEFAULT_ANALOG_HEIGHT);

    m_channels.append(ch);
    return ch;
}

DecodeChannel *Session::addDecodeChannel(QString name, Decoder *decoder)
{
    DecodeChannel *ch = new DecodeChannel(decoder);
    ch->setChannelName(name);
    ch->setChannelHeight(DEFAULT_DECODER_HEIGHT);

    m_channels.append(ch);
    return ch;
}






//--------------------------------------------------------------------------
//
//
//
//--------------------------------------------------------------------------

GenericChannel *Session::getGenericChannel(int channelIdx)
{
    assert(0 <= channelIdx && channelIdx < m_channels.size());
    return m_channels[channelIdx];
}


/**
 * @brief Returns a list of all digital channels.
 */
QVector<DigitalChannel *> Session::getDigitalChannels()
{
    QVector<DigitalChannel*> list;
    for(GenericChannel *ch :  m_channels)
    {
        DigitalChannel *diCh = ch->getDigitalChannel();
        if(diCh)
            list += diCh;
    }
    return list;
}


QVector<AnalogChannel *> Session::getAnalogChannels()
{
    QVector<AnalogChannel*> list;
    for(GenericChannel *ch :  m_channels)
    {
        AnalogChannel *anCh = ch->getAnalogChannel();
        if(anCh)
            list += anCh;
    }
    return list;
}


QVector<DecodeChannel *> Session::getDecodeChannels()
{
    QVector<DecodeChannel*> list;
    for(GenericChannel *ch :  m_channels)
    {
        DecodeChannel *deCh = ch->getDecodeChannel();
        if(deCh)
            list += deCh;
    }
    return list;
}


DigitalChannel *Session::getDigitalChannelByName(QString name)
{
    GenericChannel *gch = getChannelByName(name);
    if(gch)
        return gch->getDigitalChannel();
    return nullptr;
}

AnalogChannel *Session::getAnalogChannelByName(QString name)
{
    GenericChannel *gch = getChannelByName(name);
    if(gch)
        return gch->getAnalogChannel();
    return nullptr;
}


GenericChannel *Session::getChannelByName(QString name)
{
    for(GenericChannel* gh : m_channels)
    {
        if(gh->getChannelName() == name)
            return gh;
    }
    return nullptr;
}


DigitalChannel *Session::getDigitalChannel(int channelIdx)
{
    assert(0 <= channelIdx && channelIdx < m_channels.size());
    if(channelIdx < 0)
        return nullptr;
    return m_channels[channelIdx]->getDigitalChannel();
}

AnalogChannel *Session::getAnalogChannel(int channelIdx)
{
    assert(0 <= channelIdx && channelIdx < m_channels.size());
    if(channelIdx < 0)
        return nullptr;
    return m_channels[channelIdx]->getAnalogChannel();
}

DecodeChannel *Session::getDecodedChannel(int channelIdx)
{
    assert(0 <= channelIdx && channelIdx < m_channels.size());
    if(channelIdx < 0)
        return nullptr;
    return m_channels[channelIdx]->getDecodeChannel();
}

void Session::removeDecodedChannels()
{
    QVector<GenericChannel*> channels;

    for(GenericChannel* gh : m_channels)
    {
        if(gh->getDecodeChannel())
            delete gh;
        else
            channels.append(gh);
    }

    m_channels = channels;
}



Session::~Session()
{
    for(GenericChannel* gh : m_channels)
    {
        delete gh;
    }

}


/**
* @brief Gets total bandwidth of capture
* @return Bandwidth in bytes per second.
*/
int64_t Session::getBandwidth() const
{
    int64_t bw = 0;
    QVector<DigitalChannel*> list;
    for(GenericChannel *ch :  m_channels)
    {
        DigitalChannel *diCh = ch->getDigitalChannel();
        if(diCh)
            bw += diCh->getSampleRate()/8;
        AnalogChannel *anCh = ch->getAnalogChannel();
        if(anCh)
            bw += anCh->getSampleRate();

    }
    return bw;
}



int64_t Session::getSampleRate() const
{
    int64_t maxSps = 0;
    QVector<DigitalChannel*> list;
    for(GenericChannel *ch :  m_channels)
    {
        DigitalChannel *diCh = ch->getDigitalChannel();
        if(diCh)
            maxSps = std::max(maxSps, diCh->getSampleRate());
        AnalogChannel *anCh = ch->getAnalogChannel();
        if(anCh)
            maxSps = std::max(maxSps, anCh->getSampleRate());

    }

   return maxSps;
}


int Session::getChannelCount() const
{

    return m_channels.size();
}

QString Session::getChannelLabel(int channelIdx)
{
    return m_channels[channelIdx]->getChannelLabel();
}

void Session::setChannelLabel(int channelIdx, QString label)
{
    m_channels[channelIdx]->setChannelLabel(label);

}



int64_t Session::getSampleRate(int channelIdx) const
{
    DigitalChannel *diCh = m_channels[channelIdx]->getDigitalChannel();
    AnalogChannel *anCh = m_channels[channelIdx]->getAnalogChannel();
    if(diCh)
        return diCh->getSampleRate();
    if(anCh)
        return anCh->getSampleRate();
    assert(0);
    return 1;
}







QString Session::getChannelName(int channelIdx)
{
    return m_channels[channelIdx]->getChannelName();
//    QString name;
//    name = QString::asprintf("CH%d", channelIdx+1);
//    return name;
}

