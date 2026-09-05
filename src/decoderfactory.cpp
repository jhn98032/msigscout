#include "decoderfactory.h"

#include "decoders/decoderserial.h"
#include "decoders/decoderspi.h"


DecoderFactory::DecoderFactory(QObject *parent)
    : QObject{parent}
{
    registerDecoder("serial", DecoderSerial::createSerialDecoder);
    registerDecoder("spi", DecoderSpi::createSpiDecoder);
}




DecoderFactory *DecoderFactory::getFactory()
{
    static DecoderFactory df;
    return &df;
}


Decoder *DecoderFactory::createDecoder(QString name)
{
    for(DecoderInfo &info : m_decoders)
    {
        if(info.name == name)
            return info.func();
    }
    return nullptr;
}

void DecoderFactory::registerDecoder(QString name, CreateDecoderFunc createFunc)
{
    DecoderInfo info;
    info.func = createFunc;
    info.name = name;
    m_decoders += info;
}


QStringList DecoderFactory::getDecoderNames()
{
    QStringList names;
    for(DecoderInfo &info : m_decoders)
        names += info.name;
    return names;
}


