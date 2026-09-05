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







