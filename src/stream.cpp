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

#include "stream.h"

#include <QMutexLocker>


StreamUnit::StreamUnit(QObject *parent)
    : QObject{parent}
    ,m_inputSampleRate(0)
    ,m_origoIdx(0)
{
}



void StreamUnit::addInput(BinBuffer *buffer)
{
    {
        QMutexLocker lock(&m_mutex);
        m_inBuffers.enqueue(buffer);
    }
    emit onDataInput();
}


void StreamUnit::sendOutput(const BinBuffer &buffer)
{
    QMutexLocker lock(&m_mutex);
    for(StreamUnit * dest : m_dests)
    {
        BinBuffer *copy = new BinBuffer;
        copy->append(buffer);
        dest->addInput(copy);
    }

}


int64_t StreamUnit::getSampleRate() const
{
    return m_inputSampleRate;
}


void StreamUnit::setInputSampleRate(int64_t sampleRate)
{
    m_inputSampleRate = sampleRate;
}


BinBuffer *StreamUnit::getInput()
{
    QMutexLocker lock(&m_mutex);
    if(m_inBuffers.isEmpty())
        return nullptr;
    return m_inBuffers.dequeue();
}


void StreamUnit::addDest(StreamUnit *dest)
{
    QMutexLocker lock(&m_mutex);
    assert(m_dests.contains(dest) == false);
    m_dests.append(dest);
}


void StreamUnit::removeDest(StreamUnit *dest)
{
    assert(0);
    m_dests.removeAll(dest);
}

void StreamUnit::clearAllDest()
{
    QMutexLocker lock(&m_mutex);
    m_dests.clear();

}


/**
 * @brief Returns the time of the first sample in the stream.
 */
int64_t StreamUnit::getOrigoIdx() const
{
    return m_origoIdx;
}


/**
 * @brief Sets the time of the first sample in the stream.
 */
void StreamUnit::setOrigoIdx(int64_t origoT)
{
    m_origoIdx = origoT;
}







