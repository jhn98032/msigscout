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

    addInputChannel("MOSI");
    addInputChannel("MISO");
    addInputChannel("SCK");
    addInputChannel("CS");


    m_conf.restoreDefaults();
}


QString DecoderSpi::getOutputName(int outIdx)
{
    if(outIdx == 0)
        return "MOSI";
    else
        return "MISO";
}



Decoder *DecoderSpi::createSpiDecoder()
{
    DecoderSpi *decoder = new DecoderSpi;
    return decoder;
}


void DecoderSpi::dispatchData()
{
    //BinBuffer *inBuf = m_inputStream.getInput();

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

