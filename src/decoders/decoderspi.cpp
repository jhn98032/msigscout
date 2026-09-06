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


void DecoderSpi::dispatchData()
{
    /*
    //BinBuffer *inBuf = m_inputStream.getInput();
    BinBuffer *inCsBuf = m_inCs->getInput();
    if(!inCsBuf)
        return;
    int buffIdx = 0;
    while(buffIdx < inCsBuf->getSampleCount())
    {
        switch(m_state)
        {
        case CS_HIGH:
        {
            int lowIdx = inCsBuf->find(buffIdx, false);
            if(lowIdx != -1)
            {
                buffIdx = lowIdx;
                m_state = CS_LOW;
            }
        };break;
        case CS_LOW:
        {

        };break;
        }
    }
    delete inCsBuf;

    m_inputSampleOrigo += inCsBuf->getSampleCount();
*/
}



QString DecoderSpi::getTriggerTooltip()
{
    QString str;
    str = "Example: \"MOSI:0xff\"";
    return str;
}


QString DecoderSpi::dataToString(const void *dataPtr)
{
    Q_UNUSED(dataPtr);
    return "";
}

