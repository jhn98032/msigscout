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

#include "decoderspi.h"

#include "log.h"
#include "qtutil.h"
#include "util.h"






//---------------------------------------------------------
//
//
//
//
//---------------------------------------------------------

DecoderSpi::DecoderSpi(QObject *parent)
    : Decoder(parent)
{

    QStringList enumValues = {"Low", "High"};

    m_conf.addEnum(&m_confCpol,0, enumValues, "", "CPOL", true,  "Clock idle");


    m_conf.addEnum(&m_confCpha,0, enumValues, "", "CPHA", true,  "Clock edge");
    m_conf.addEnum(&m_confCsPolarity,0, enumValues, "", "CS Polarity", true,  "Chipselect polarity");
    m_conf.addInt(&m_confWordSize,8, "", "Word size", true,  "Word size (8,12,16 or 32)");

    QStringList enumValuesBitOrder = {"MSB first", "MSB last"};
    m_conf.addEnum(&m_confBitOrder,0, enumValuesBitOrder, "", "Bit order", true,  "Bit order");


    m_inMosi = addInputChannel("MOSI");
    m_inMiso = addInputChannel("MISO");
    m_inSck = addInputChannel("SCK");
    m_inCs = addInputChannel("CS");

    m_outMosi = addOutputChannel("MOSI");
    m_outMiso = addOutputChannel("MISO");

    m_conf.restoreDefaults();

    m_state = CS_HIGH;
}





Decoder *DecoderSpi::createSpiDecoder()
{
    DecoderSpi *decoder = new DecoderSpi;
    return decoder;
}



void DecoderSpi::start()
{
    m_buffPos = 0;


    int64_t sampleRate = getInputChannel(0)->getSampleRate();
    m_outMiso->deCh->setSampleRate(sampleRate);
    m_outMosi->deCh->setSampleRate(sampleRate);

    Decoder::start();
}

void DecoderSpi::dispatchData()
{
    DigitalChannel *csCh = m_inCs->m_diCh;
    DigitalChannel *clkCh = m_inSck->m_diCh;
    DigitalChannel *misoCh = m_inMiso->m_diCh;
    DigitalChannel *mosiCh = m_inMosi->m_diCh;

    m_buffPos = std::max(m_buffPos, getFirstValidIdx());

    while(m_buffPos <= getLastValidIdx())
    {
        typedef enum {IDLE,  START} STATE;
        static STATE m_state;


        switch(m_state)
        {
        case IDLE:
        {
            int64_t foundPos = csCh->findValue(m_buffPos, false);
            if(foundPos != -1)
            {
                m_clockEdgeCnt = 0;
                m_mosiData = 0;
                m_misoData = 0;
                m_buffPos = foundPos;
                m_startPos = foundPos;
                m_state = START;

                m_lastCsPos = -1;


            }
            else
                m_buffPos = getLastValidIdx()+1;
        };break;
        case START:
        {
            // Get pos when CS is going inactive
            if(m_lastCsPos < 0)
                m_lastCsPos = csCh->findValue(m_buffPos, true);

            // Find clock edge
            bool clk;
            int64_t edgePos = clkCh->findValueChange(m_buffPos, true, &clk);

            // CS going inactive before clock edge?
            if(m_lastCsPos != -1 && ((edgePos != -1 && m_lastCsPos < edgePos) || edgePos == -1))
            {
                m_buffPos = m_lastCsPos;
                m_state = IDLE;
            }
            else if(edgePos != -1)
            {
                if(clk)
                {
                    m_misoData = (m_misoData<<1) | misoCh->getSample(edgePos);
                    m_mosiData = (m_mosiData<<1) | mosiCh->getSample(edgePos);
                }

                m_clockEdgeCnt++;
                if(m_clockEdgeCnt == 1)
                    m_startPos = edgePos;
                else if(m_clockEdgeCnt == 16)
                {
                    CustomData data;
                    data.m_data = m_confBitOrder ? m_misoData : (bitReverseU32((uint32_t)m_misoData)>>(32-m_confWordSize));
                    m_outMiso->deCh->addSection(m_startPos, edgePos-m_startPos+1, &data, sizeof(data));
                    data.m_data = m_confBitOrder ? m_mosiData : (bitReverseU32((uint32_t)m_mosiData)>>(32-m_confWordSize));
                    m_outMosi->deCh->addSection(m_startPos, edgePos-m_startPos+1, &data, sizeof(data));

                    m_misoData = 0;
                    m_mosiData = 0;
                    m_clockEdgeCnt = 0;
                }

                m_buffPos = edgePos;

            }
            else
                m_buffPos = getLastValidIdx()+1;

        };break;
        default:assert(0);break;
        }

    }


}



QString DecoderSpi::getTriggerTooltip()
{
    QString str;
    str = "Example: \"MOSI:0xff\"";
    return str;
}


QString DecoderSpi::dataToString(const void *dataPtr)
{
    CustomData *data = (CustomData*)dataPtr;

    return QString::asprintf("0x%02x", data->m_data);
}

