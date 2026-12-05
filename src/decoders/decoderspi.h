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

#ifndef FILE_DECODERSPI_H
#define FILE_DECODERSPI_H

#include <QObject>
#include <QVariant>
#include <QStringList>

#include "session.h"

#include "../decoder.h"



class DecoderSpi :  public Decoder
{
public:
    DecoderSpi(QObject *parent = nullptr);


    struct  __attribute__((packed))  CustomData
    {
        uint8_t m_data;
    };
    int getBlockDataSize() const { return sizeof(CustomData); }
    QString dataToString(const void *dataPtr);
   // virtual void *getEmptyData() { return nullptr; }




    QString getName() const { return "SPI"; }

    void dispatchData();

    QString getTriggerTooltip();


    void clearTriggerConfig() {}
    void setTriggerConfig(QString trigger) { Q_UNUSED(trigger); }

    void start();

    static Decoder *createSpiDecoder();



private:
    int m_confCpol;
    int m_confCpha;
    int m_confCsPolarity;
    int m_confWordSize;         //!<   Number of bits for each word
    int m_confBitOrder;

    Decoder::OutputChannel* m_outMosi;
    Decoder::OutputChannel* m_outMiso;
    Decoder::InputChannel* m_inMiso;
    Decoder::InputChannel* m_inMosi;
    Decoder::InputChannel* m_inCs;
    Decoder::InputChannel* m_inSck;

    size_t m_inputSampleOrigo;  // The sample index of the first input sample received
    enum { CS_HIGH, CS_LOW} m_state;

    int64_t m_buffPos;
    uint8_t m_mosiData;
    uint8_t m_misoData;
    int m_clockEdgeCnt;
    int64_t m_startPos; // Start sample of SPI byte
    int64_t m_lastCsPos; // Last sample before CS goes inactive

};
#endif // FILE_DECODERSPI_H
