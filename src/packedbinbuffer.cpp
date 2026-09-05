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

#include "buffer.h"
#include "packedbinbuffer.h"

#define MIN_BUFFER_SIZE     2048



PackedBinBuffer::PackedBinBuffer()
    : m_data(nullptr)
    ,m_sampleCount(0)
    ,m_bytesUsed(0)
    ,m_maxSize(0)
{
}

PackedBinBuffer::PackedBinBuffer(const PackedBinBuffer &src)
    : m_data(nullptr)
    ,m_sampleCount(0)
    ,m_bytesUsed(0)
    ,m_maxSize(0)
{

    append(src);
}



PackedBinBuffer::~PackedBinBuffer()
{
    delete [] m_data;
}





void PackedBinBuffer::append(const PackedBinBuffer &src)
{
    ensureSize(m_bytesUsed+src.m_bytesUsed);
    if(m_sampleCount%8 == 0)
    {
        memcpy(m_data+m_bytesUsed, src.m_data, src.m_bytesUsed);
        m_bytesUsed += src.m_bytesUsed;
        m_sampleCount += src.m_sampleCount;
    }
    else
    {
        for(size_t i = 0;i < src.getSampleCount();i++)
            append(src.getAt(i));
    }

}



bool PackedBinBuffer::isEmpty() const
{
    return m_sampleCount == 0 ? true : false;
}


/**
 * @brief Ensure that the specific number of samples can be held in m_data.
 */
void PackedBinBuffer::ensureSize(int s)
{

    if(s >= m_maxSize)
    {
        m_maxSize = std::max(MIN_BUFFER_SIZE, m_maxSize);

        while(s >= m_maxSize)
            m_maxSize *= 2;
        uint8_t *newData = new uint8_t[m_maxSize];
        memcpy(newData, m_data, m_bytesUsed);
        delete [] m_data;
        m_data = newData;
    }
}


/**
 * @brief Removes items at the start of the buffer.
 * @param count     Number of samples to remove from the beginning.
 */
void PackedBinBuffer::trimLeft(int count)
{
    if(count <= 0)
        return;
    count = std::min(m_sampleCount, count);
    if(count == 0)
    {
        clear();
        return;
    }
    int newSampleCount = m_sampleCount-count;
    int newByteCount = ((newSampleCount+7)/8);
    m_maxSize = newByteCount;
    uint8_t *newData = new uint8_t[m_maxSize];
    memset(newData, 0, m_maxSize);
    int outIdx = 0;
    for(int i = count;i < m_sampleCount;i++)
    {
        uint8_t s = getAt(i) ? 1 : 0;

        newData[outIdx/8] |= s << (outIdx%8);
        outIdx++;
    }
    delete [] m_data;
    m_data = newData;
    m_sampleCount = newSampleCount;
    m_bytesUsed = newByteCount;
}


/**
 * @brief Removes items at the end of the buffer.
 * @param count     Number of samples to remove at the end of the buffer.
 */
void PackedBinBuffer::trimRight(int count)
{
    m_sampleCount -= count;
    if(m_sampleCount < 0)
        m_sampleCount = 0;
    m_bytesUsed= (m_sampleCount+7)/8;
}


void PackedBinBuffer::append(bool c)
{
    ensureSize(m_bytesUsed+1);
    int index = m_sampleCount;
    int bitIdx = index%8;
    int byteIdx = index/8;
    if(c)
        m_data[byteIdx] |= (1<<bitIdx);
    else
        m_data[byteIdx] &= ~(1<<bitIdx);
    m_sampleCount++;
    m_bytesUsed = (m_sampleCount+7)/8;

}


void PackedBinBuffer::append(bool c, int count)
{
    for(int i = 0;i < count;i++)
        append(c);
}


size_t PackedBinBuffer::getSampleCount() const
{
    return m_sampleCount;
}


size_t PackedBinBuffer::getBytesUsed() const
{
    return m_bytesUsed;
}


void PackedBinBuffer::clear()
{
    m_sampleCount = 0;
    m_bytesUsed = 0;
    delete [] m_data;
    m_data = nullptr;
    m_maxSize = 0;
}


bool PackedBinBuffer::operator [] (int index) const
{
    return getAt(index);
}


bool PackedBinBuffer::getAt(int index) const
{
    assert(index < m_sampleCount);
    assert(0 <= index);

    int bitIdx = index%8;
    int byteIdx = index/8;
    return (m_data[byteIdx]>>bitIdx & 0x1);
}



SigState PackedBinBuffer::getSample(size_t firstIdx, size_t lastIdx) const
{
    SigState thisState;
    if(isEmpty())
        return Low;

    const size_t maxIdx = m_sampleCount-1;
    firstIdx = std::min(firstIdx,maxIdx);
    lastIdx = std::min(lastIdx,maxIdx);



    char firstV = getAt(firstIdx);
    thisState = firstV ? High : Low;
    for(size_t sampleIdx = firstIdx+1;sampleIdx <= lastIdx;sampleIdx++)
    {
        char v = getAt(sampleIdx);
        if(v != firstV)
        {
            thisState = Both;
            break;
        }
    }
    return thisState;
}




