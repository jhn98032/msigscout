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

#include "decoderserial.h"

#include "log.h"
#include "qtutil.h"


//---------------------------------------------------------
//
//
//
//
//---------------------------------------------------------

DecoderSerial::DecoderSerial(QObject *parent)
    : Decoder(parent)
    ,m_lastBitSamplePos(0)
{
    m_lastOrigoIdx = 0;
    m_lastBitIdx = -1;
    m_buffPos = 0;

    m_byteStartSampleIdx = -1;

    m_outChannel = addOutputChannel("Serial");

    m_conf.addInt(&m_baudrate, 115200, "", "Baudrate", true, "Baudrate...");

    QStringList enumValues = {"None", "Odd", "Even"};

    m_conf.addEnum(&m_parity, 0, enumValues, "", "Parity", true, "Parity...");

    inChan = addInputChannel("Serial");


    m_conf.restoreDefaults();


}





void DecoderSerial::start()
{
    m_lastBitIdx = -1;
    m_lastBitSamplePos = 0;
    m_byteStartSampleIdx = -1;
    m_buffPos = 0;

    m_charQueue.clear();


    DecodeChannel *deCh = m_outChannel->deCh;
    DigitalChannel *diCh = inChan->m_diCh;
    assert(diCh != nullptr);
    if(diCh)
    {
        int64_t sampleRate = diCh->getSampleRate();
        deCh->setSampleRate(sampleRate);

        m_buffPos = diCh->getFirstValidIdx();
    }
    Decoder::start();
}

/*
void *DecoderSerial::getEmptyData()
{
    //TODO
    static     CustomData  empty;
#ifndef NDEBUG
    empty.magic = 0x67;
#endif
    empty.m_isData = false;
    empty.m_byte = 0;
    return &empty;
}
*/

QString DecoderSerial::dataToString(const void *dataPtr)
{
    assert(dataPtr != nullptr);
    const CustomData *data = (const CustomData *)dataPtr;
    assert(data->magic == 0x67);
    if(!data->m_isData)
        return "";
    uint8_t byte = data->m_byte;
    QString text = QString::asprintf("0x%02x", byte);
    if(byte == '\r')
        text += " '\\r'";
    else if(byte == ' ')
        text += " ' '";
    else if(byte == '\n')
        text += " '\\n'";
    else if( 33 <= byte && byte <= 126)
        text += QString::asprintf(" '%c'", byte);

    return text;
}

Decoder *DecoderSerial::createSerialDecoder()
{
    DecoderSerial *decoder = new DecoderSerial;
    return decoder;
}



void DecoderSerial::clearTriggerConfig()
{
    m_triggerList.clear();
}


/**
 * @brief Sets the trigger condition.
 * @param trigger       The string describing the condition.
 *
 * Two syntaxes are allowed.
 * A string inside '"' or numbers seperated with ','.
 * Example:
 *
 * setTriggerConfig(""a string"")
 * setTriggerConfig("0x12,0x13,0x22")
 *
 */
void DecoderSerial::setTriggerConfig(QString trigger)
{
    trigger = trigger.trimmed();
    m_triggerList.clear();
    if(trigger.startsWith("\""))
    {
        trigger = trigger.mid(1, trigger.length()-2);
        for(QChar c : trigger)
            m_triggerList += c.toLatin1();
    }
    else
    {
        trigger.replace(",", ";");
        for(QString token : trigger.split(','))
        {
            m_triggerList += token.toInt(nullptr,0);
        }
    }

}



QString DecoderSerial::getTriggerTooltip()
{
    QString str;
    str = "Example: \"Text:HEJ\"";
    return str;
}


void DecoderSerial::checkTrigger(uint8_t byte)
{
    if(m_triggerList.isEmpty())
        return;
    //
    char c1 = m_triggerList.first();
    char c2 = byte;
    if(m_charQueue.isEmpty() && c1 != c2)
    {
        return;
    }

    m_charQueue.append(byte);

    int lastIdx = m_charQueue.size()-1;
    if(m_charQueue[lastIdx] != m_triggerList[lastIdx])
    {
        while(!m_charQueue.isEmpty() && memcmp(m_triggerList.data(), m_charQueue.data(), m_charQueue.count()) != 0)
            m_charQueue.removeFirst();
    }
    else if(m_charQueue.size() == m_triggerList.size())
    {
        m_charQueue.clear();
        emit onTriggered();
    }
}

void DecoderSerial::dispatchData()
{
    DecodeChannel *deCh = m_outChannel->deCh;
    DigitalChannel *diCh = inChan->m_diCh;

    int64_t sampleRate = inChan->getSampleRate();
    int baudRate = m_baudrate;


    double sampleFactor = (double)sampleRate/(double)baudRate;

    uint8_t byte = 0;

    m_buffPos = std::max(m_buffPos, diCh->getFirstValidIdx());

    while(m_buffPos <= diCh->getLastValidIdx())
    {
        const int64_t bufIdx_ = m_buffPos;
        const int64_t idx2 = bufIdx_;

        // Wait for the start of a byte
        if(m_byteStartSampleIdx == -1)
        {
            int64_t foundPos = diCh->findValue(bufIdx_, false);
            assert(bufIdx_ <= foundPos || foundPos == -1);
             if(foundPos < sampleFactor && foundPos != -1)
                foundPos = diCh->findValue(foundPos, false);
             assert(bufIdx_ <= foundPos || foundPos == -1);

            if(foundPos != -1)
            {
                // Get sample of first bit
                m_byteStartSampleIdx = foundPos + (sampleFactor/2.0);

                // Do not sample to close to the last bit (faster than the baudrate)
                m_byteStartSampleIdx = std::max((int)(m_lastBitSamplePos + sampleFactor), (int)m_byteStartSampleIdx);

                m_buffPos = m_byteStartSampleIdx;
                m_lastBitIdx = -1;

                assert(foundPos < (int64_t)m_buffPos || m_byteStartSampleIdx == -1);

            }
            else
                m_buffPos = diCh->getLastValidIdx()+1;

            assert(idx2 < (int64_t)m_buffPos || m_byteStartSampleIdx == -1);


        }
        // Are we in the middle of the bit?
        else
        {
            char v = diCh->getSample(bufIdx_) ? 1 : 0;

            m_lastBitSamplePos = m_buffPos;

            int bitIdx = m_lastBitIdx+1;
            int64_t nextSamplePos = m_byteStartSampleIdx + (int)((double)(bitIdx+1)*sampleFactor);
            if(bitIdx == 9)
            {
                // Stop bit should be a '1'
                //assert(v == 1);

                int preFactor = (sampleFactor/2.0);
                int64_t startIdx = ((double)m_byteStartSampleIdx - preFactor);
                //MTime startT = MTime::fromSeconds(startIdx, sampleRate);
                int durationSamples = (idx2 - m_byteStartSampleIdx + 1 + sampleFactor);
                //MTime duration(durationSamples, sampleRate);

                CustomData data;
                if(deCh->isEmpty())
                {
                   data.m_isData = false;
                    data.m_byte = 0;
#ifndef NDEBUG
                   data.magic = 0x67;
#endif
                   deCh->addSection(diCh->getFirstValidIdx(), (startIdx)-0+1, &data, sizeof(data));
                }

                data.m_isData = true;
                data.m_byte = byte;
#ifndef NDEBUG
                data.magic = 0x67;
#endif
                checkTrigger(byte);
                deCh->addSection(startIdx, durationSamples, &data, sizeof(data));

                // Restart
                m_lastBitIdx = -1;
                m_byteStartSampleIdx = -1;
            }
            else
            {
                if(bitIdx == 0)
                    byte = 0;
                else if(bitIdx == 9)
                {
                    // stop bit
                }
                else
                    byte = (v<<7) |  (byte>>1);

                m_lastBitIdx = bitIdx;
                assert(idx2 < (int64_t)nextSamplePos);
            }
            assert(idx2 < (int64_t)nextSamplePos || m_byteStartSampleIdx == -1);
            m_buffPos = nextSamplePos;
        }
        assert(idx2 < (int64_t)m_buffPos || m_byteStartSampleIdx == -1);


    }


}

