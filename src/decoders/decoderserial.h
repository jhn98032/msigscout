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

#ifndef FILE_DECODERSERIAL_H
#define FILE_DECODERSERIAL_H

#include <QObject>
#include <QVariant>
#include <QStringList>

#include "session.h"

#include "../decoder.h"


class DecoderSerial :  public Decoder
{
public:
    DecoderSerial(QObject *parent = nullptr);

    struct  __attribute__((packed))  CustomData
    {
        bool m_isData;
        char m_byte;
#ifndef NDEBUG
        char magic;
#endif
    };

    int getBlockDataSize() const { return sizeof(CustomData); }
    QString dataToString(const void *dataPtr);

    static Decoder *createSerialDecoder();

    void dispatchData();

    void *getEmptyData();


    QString getTriggerTooltip();

    virtual void start();

    void clearTriggerConfig();
    void setTriggerConfig(QString trigger);

    QString getName() const { return "Serial"; }

private:
    void checkTrigger(uint8_t byte);


public:

    int64_t m_lastBitSamplePos; //!< The sampling position of the last bit
    int64_t m_startPos;     //!< The position where the next bit sampling should be done at
    int64_t m_byteStartSampleIdx;   // The sampling position of the first bit
    int m_lastBitIdx;

    int m_baudrate;
    int m_parity;
    int m_inputChannelIdx;

    QVector<char> m_triggerList;
    QVector<char> m_charQueue;
    InputChannel *inChan;
    Decoder::OutputChannel *m_outChannel;
    int64_t m_lastOrigoIdx;

};


#endif // FILE_DECODERSERIAL_H
