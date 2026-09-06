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

#include "stream.h"
#include "session.h"

#include "../decoder.h"



class DecoderSpi :  public Decoder
{
public:
    DecoderSpi(QObject *parent = nullptr);

    QString getName() const { return "SPI"; }

    void dispatchData();

    QString getTriggerTooltip();

    int getBlockDataSize() const { return 2; }
    QString dataToString(const void *dataPtr);
    virtual void *getEmptyData() { return nullptr; }

    void clearTriggerConfig() {}
    void setTriggerConfig(QString trigger) { Q_UNUSED(trigger); }


    static Decoder *createSpiDecoder();



private:
    int m_confCpol;
    int m_confCpha;
    int m_confCsPolarity;
    int m_confWordSize;
    int m_confBitOrder;

    Decoder::OutputChannel* m_outMosi;
    Decoder::OutputChannel* m_outMiso;
    Decoder::InputChannel* m_inMiso;
    Decoder::InputChannel* m_inMosi;
    Decoder::InputChannel* m_inCs;
    Decoder::InputChannel* m_inSck;

    size_t m_inputSampleOrigo;  // The sample index of the first input sample received
    enum { CS_HIGH, CS_LOW} m_state;

};
#endif // FILE_DECODERSPI_H
