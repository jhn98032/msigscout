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
    m_inputSampleOrigo = 0;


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



void Decoder::setInputSampleRate(int inIdx, int64_t sampleRate)
{
    for(OutputChannel *outChan :m_outputs)
    {
        if(outChan->deCh)
            outChan->deCh->setSampleRate(sampleRate);
    }
    m_inputs[inIdx]->m_inputStreams.setInputSampleRate(sampleRate);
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


Decoder::InputChannel* Decoder::addInputChannel(QString name)
{
    InputChannel *inChan = new InputChannel();
    m_inputs.append(inChan);

    connect(&inChan->m_inputStreams, &StreamUnit::onDataInput, this, &Decoder::onData);

    inChan->m_label += name;
    inChan->m_value += "";
    return inChan;
}


void Decoder::setOrigoIdx(int inIdx, int64_t origoIdx)
{
    m_inputs[inIdx]->m_inputStreams.setOrigoIdx(origoIdx);
}

void Decoder::addInput(int inIdx, BinBuffer *buffer)
{
    m_inputs[inIdx]->m_inputStreams.addInput(buffer);
}

QString Decoder::getOutputName(int outIdx)
{
    return m_outputs[outIdx]->m_label;
}


StreamUnit *Decoder::getInputStream(int inIdx)
{
    return &m_inputs[inIdx]->m_inputStreams;
}

void Decoder::setDecodeChannel(int outIdx, DecodeChannel *deCh)
{
    m_outputs[outIdx]->deCh = deCh;
}


Decoder::OutputChannel* Decoder::addOutputChannel(QString name)
{
    OutputChannel* outChan = new OutputChannel();
    outChan->m_label = name;
    m_outputs.append(outChan);
    return outChan;
}


