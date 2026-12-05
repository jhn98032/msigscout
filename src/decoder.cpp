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

#include "decoder.h"

#include "log.h"
#include "qtutil.h"


Decoder::Decoder(QObject *parent)
    : QObject(parent)
{
    m_buffPos = 0;


    m_conf.addString(&m_label, "", "", "Name", true, "Name of bus");

}

Decoder::~Decoder()
{

    for(InputChannel* inChan : m_inputs)
    {
        delete inChan;
    }
}



/**
 * @brief Called once to prepare the decoder for data before the first datablock.
 */
void Decoder::start()
{


}


void Decoder::onData()
{
    dispatchData();
}



/**
 * @brief Sets samplerate of a channel
 * @param inIdx     The input channel to operate on
 * @todo Handle different samplesrates per channel
 */
void Decoder::setInputSampleRate(int inIdx, int64_t sampleRate)
{

    Q_UNUSED(inIdx);
    for(OutputChannel *outChan :m_outputs)
    {
        if(outChan->deCh)
            outChan->deCh->setSampleRate(sampleRate);
    }
}


int Decoder::getInputChannelCount() const
{
    return m_inputs.size();
}


void Decoder::setInputChannelValue(int inIdx, QString name)
{
    m_inputs[inIdx]->m_value = name;
}


/**
 * @brief Returns the name of the Decoder input channel. Eg: "D0"
 */
QString Decoder::getInputChannelValue(int inIdx) const
{
    return m_inputs[inIdx]->m_value;
}


QString Decoder::getInputChannelLabel(int inIdx) const
{
    return m_inputs[inIdx]->m_label;
}


/**
 * @brief Returns the index of the first valid data from the input channels.
 */
int64_t Decoder::getFirstValidIdx()
{
    int64_t firstIdx = 0;
    for(InputChannel* inCh : m_inputs)
    {
        if(inCh->m_diCh)
            firstIdx = std::max(firstIdx, inCh->m_diCh->getFirstValidIdx());
    }
    return firstIdx;
}



/**
 * @brief Returns the index of the last valid data from the input channels.
 */
int64_t Decoder::getLastValidIdx()
{
    int64_t lastIdx = -1;
    for(InputChannel* inCh : m_inputs)
    {
        if(inCh->m_diCh)
        {
            if(lastIdx == -1)
                lastIdx = inCh->m_diCh->getLastValidIdx();
            else
                lastIdx = std::min(lastIdx, inCh->m_diCh->getLastValidIdx());
        }
    }
    return lastIdx;
}


Decoder::InputChannel* Decoder::addInputChannel(QString name)
{
    InputChannel *inChan = new InputChannel();
    m_inputs.append(inChan);

    inChan->m_diCh = nullptr;
    inChan->m_label += name;
    inChan->m_value += "";
    return inChan;
}




QString Decoder::getOutputName(int outIdx)
{
    return m_outputs[outIdx]->m_label;
}


DigitalChannel *Decoder::getInputChannel(int inIdx)
{
    return m_inputs[inIdx]->m_diCh;
}


void Decoder::setInputChannel(int inIdx, DigitalChannel *diCh)
{
    m_inputs[inIdx]->m_diCh = diCh;
}

void Decoder::setDecodeChannel(int outIdx, DecodeChannel *deCh)
{
    m_outputs[outIdx]->deCh = deCh;
}


DecodeChannel *Decoder::getDecodeChannel(int outIdx)
{
    return m_outputs[outIdx]->deCh;
}

Decoder::OutputChannel* Decoder::addOutputChannel(QString name)
{
    OutputChannel* outChan = new OutputChannel();
    outChan->m_label = name;
    m_outputs.append(outChan);
    return outChan;
}


