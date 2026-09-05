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


