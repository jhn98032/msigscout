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

#define MIN_BUFFER_SIZE     2048



RleBinBuffer::RleBinBuffer()
    : m_data(nullptr)
    ,m_count(0)
    ,m_maxSize(0)
    ,m_sampleCount(0)
    ,m_cachedByteIdx(0)
    ,m_cachedSampleOffset(0)

{
}

RleBinBuffer::RleBinBuffer(const RleBinBuffer &src)
    : m_data(nullptr)
    ,m_count(0)
    ,m_maxSize(0)
    ,m_sampleCount(0)
    ,m_cachedByteIdx(0)
    ,m_cachedSampleOffset(0)
{

    append(src);
}



RleBinBuffer::~RleBinBuffer()
{
    delete [] m_data;
}





void RleBinBuffer::append(const RleBinBuffer &src)
{
    ensureSize(m_count+src.m_count+2);
    // Add zero 'High' entry if needed
    if(m_count%2 != 0)
        m_data[m_count++] = 0;

    memcpy(m_data+m_count, src.m_data, src.m_count);
    m_count += src.m_count;

    m_sampleCount += src.m_sampleCount;
}



/**
 * @brief Appends a RLE encoded buffer to the end of the buffer.
 * @param data          Pointer to rle encoded data. 'L' length is first byte followed by 'H' length in the second byte.
 * @param count         Numer of bytes in data.
 * @param sampleCount   Number of samples in data.
 */
void RleBinBuffer::appendRleBuffer(uint8_t *data, int count, int sampleCount)
{
    assert(count > 0);

    ensureSize(m_count+count+1);

#ifndef NDEBUG
    int readSamples = 0;
    for(int i = 0;i < count;i++)
        readSamples += data[i];
    assert(sampleCount == readSamples);
#endif

    if(data[0] == 0 && m_count%2 != 0)
    {
        data++;
        count--;
    }
    else if(m_count%2 != 0)
        m_data[m_count++] = 0;

    memcpy(m_data+m_count, data, count);
    m_count += count;
    m_sampleCount += sampleCount; //!< Number of samples

}


bool RleBinBuffer::isEmpty() const
{
    return m_count == 0 ? true : false;
}


/**
 * @brief Ensure that the specific number of bytes can be held in m_data.
 */
void RleBinBuffer::ensureSize(int wantedSize)
{
    if(wantedSize > m_maxSize)
    {
        m_maxSize = std::max(MIN_BUFFER_SIZE, m_maxSize);

        while(wantedSize > m_maxSize)
            m_maxSize *= 2;
        uint8_t *newData = new uint8_t[m_maxSize];
        memcpy(newData, m_data, m_count);
        delete [] m_data;
        m_data = newData;
    }
}


/**
 * @brief Removes items at the start of the buffer.
 * @param count     Number of samples to remove from the beginning.
 */
void RleBinBuffer::trimLeft(int count)
{
    m_cachedByteIdx = 0;
    m_cachedSampleOffset = 0;

    if(count <= 0)
        return;
    if(m_sampleCount <= count)
    {
        clear();
        return;
    }

    m_sampleCount -= count;

    for(int i = 0;i < m_count;i++)
    {
        uint8_t *lastEntry = &m_data[i];
        if((*lastEntry) > count)
        {
            (*lastEntry) -= count;

            if(i >= 2)
            {
                if(i%2 != 0)
                    i--;
                int newStartIdx = i;
                int newCount = m_count-newStartIdx;

                m_maxSize = newCount;
                uint8_t *newData = new uint8_t[m_maxSize];
                memcpy(newData, m_data+newStartIdx, newCount);
                delete [] m_data;
                m_data = newData;
                m_count = newCount;
            }
            verify();
            return;
        }
        else
        {
            count -= (*lastEntry);
            (*lastEntry) = 0;
        }

    }
    clear();
    return;
}


/**
 * @brief Swaps the content of the buffer with another buffer.
 * @param other     The buffer to swap with.
 */
void RleBinBuffer::swap(RleBinBuffer &other)
{
    uint8_t *this_data = m_data;
    int this_count = m_count;
    int this_maxSize = m_maxSize;
    int this_sampleCount = m_sampleCount;
    int this_cachedByteIdx = m_cachedByteIdx;
    int this_cachedSampleOffset = m_cachedSampleOffset;

    m_data = other.m_data;
    m_count = other.m_count;
    m_maxSize = other.m_maxSize;
    m_sampleCount = other.m_sampleCount;
    m_cachedByteIdx = other.m_cachedByteIdx;
    m_cachedSampleOffset = other.m_cachedSampleOffset;

    other.m_data = this_data;
    other.m_count = this_count;
    other.m_maxSize = this_maxSize;
    other.m_sampleCount = this_sampleCount;
    other.m_cachedByteIdx = this_cachedByteIdx;
    other.m_cachedSampleOffset = this_cachedSampleOffset;

}



/**
 * @brief Removes items at the end of the buffer.
 * @param count     Number of samples to remove at the end of the buffer.
 */
void RleBinBuffer::trimRight(int count)
{
    m_cachedByteIdx = 0;
    m_cachedSampleOffset = 0;

    if(m_sampleCount <= count)
    {
        clear();
        return;
    }
    m_sampleCount -= count;
    for(int i = m_count-1;i >= 0;i--)
    {

        uint8_t *lastEntry = &m_data[i];
        if((*lastEntry) > count)
        {
            (*lastEntry) -= count;
            m_count = i+1;
            verify();
            return;
        }
        else
        {
            count -= (*lastEntry);
            (*lastEntry) = 0;
        }

    }
    verify();
}


void RleBinBuffer::append(bool c)
{
    ensureSize(m_count+2);
    m_sampleCount++;
    if(m_count == 0)
    {
        m_data[m_count++] = 0;
    }

    if(((!c) && m_count%2 == 1) ||
        ((c) && m_count%2 == 0) )
    {
        uint8_t *lastEntry = &m_data[m_count-1];
        if(*lastEntry < 0xff)
        {
            (*lastEntry)++;
            return;
        }
        else // Add a 0 count
        {
            m_data[m_count++] = 0;
        }
    }

    assert(m_count < m_maxSize);
    m_data[m_count++] = 1;
}


void RleBinBuffer::append(bool c, int count)
{
    m_sampleCount+=count;
    ensureSize(m_count + 1 + 3*(count/255));

    if(m_count == 0)
    {
        m_data[m_count++] = 0;
    }

    if(((!c) && m_count%2 == 1) ||
        ((c) && m_count%2 == 0) )
    {
        uint8_t *lastEntry = &m_data[m_count-1];
        int used = (*lastEntry);

        int left = 0xff-used;
        if(left >= count)
        {
            (*lastEntry)+=count;
            return;
        }
        else
        {
            (*lastEntry) = 0xff;
            count -= left;

            // Add a '0' count
            m_data[m_count++] = 0;
        }
    }


    while(count > 0)
    {
        int to_add = std::min(count, 0xff);
        assert(m_count < m_maxSize);
        m_data[m_count++] = to_add;
        count -= to_add;

        if(count > 0)
        {
            // Add a '0' count
            m_data[m_count++] = 0;
        }
    }
}

size_t RleBinBuffer::getBytesUsed() const
{
    return m_count;
}

int64_t RleBinBuffer::getSampleCount() const
{
    return m_sampleCount;
}


void RleBinBuffer::clear(bool freeMem)
{
    if(freeMem)
    {
        delete [] m_data;
        m_data = nullptr;
        m_maxSize = 0;
    }
    m_count = 0;
    m_sampleCount = 0;
    m_cachedByteIdx = 0;
    m_cachedSampleOffset = 0;
}




void RleBinBuffer::verify() const
{
#ifndef NDEBUG
    size_t totSamples = 0;
    for(int i = 0;i < m_count;i++)
    {
        totSamples += m_data[i];
    }
    assert((size_t)m_sampleCount == totSamples);
    assert(0 <= m_count);
    assert(0 <= m_maxSize);
    assert(m_count <= m_maxSize);
    assert(0 <= m_cachedByteIdx);
    assert(0 <= m_cachedSampleOffset);

#endif
}


bool RleBinBuffer::getAt(int index) const
{
    assert(index < m_sampleCount);
    assert(0 <= index);

    if(index == 0)
    {
        m_cachedByteIdx = 0;
        m_cachedSampleOffset = 0;
    }
    else
    {
        while(index < m_cachedSampleOffset)
        {
            m_cachedByteIdx--;
            m_cachedSampleOffset -= m_data[m_cachedByteIdx];
        }
    }

    // Get cache
    while(m_cachedByteIdx < m_count)
    {
        int offset = index - m_cachedSampleOffset;
        if(offset < m_data[m_cachedByteIdx])
        {
            bool v = (m_cachedByteIdx%2) ? true : false;
            //assert(v == uncached_getAt(index));
            return v;
        }
        m_cachedSampleOffset += m_data[m_cachedByteIdx];
        m_cachedByteIdx++;
    }
    assert(0);

    return false;
}



bool RleBinBuffer::uncached_getAt(int index) const
{
    bool v = false;
    int totSamples = 0;
    assert(index < m_sampleCount);
    const uint8_t *data = m_data;
    const uint8_t *endData = m_data+m_count;
    while(data < endData)
    {
        totSamples += (*data++);
        if(index < totSamples)
            return v;
        v = v ? false : true;
    }
    assert(0);
    return false;
}



SigState RleBinBuffer::getSample(int64_t firstIdx, int64_t lastIdx) const
{
    SigState thisState;
    if(isEmpty())
        return Low;

    const int64_t maxIdx = getSampleCount()-1;
    firstIdx = std::min(firstIdx,maxIdx);
    lastIdx = std::min(lastIdx,maxIdx);


    // Get first index
    bool firstV = getAt(firstIdx);
    thisState = firstV ? High : Low;
    assert((int64_t)m_cachedSampleOffset <= firstIdx);

    while((int64_t)m_cachedSampleOffset <= lastIdx)
    {
        int samplesLeft = lastIdx - m_cachedSampleOffset;
        bool v = (m_cachedByteIdx%2) ? true : false;
        uint8_t thisLen = m_data[m_cachedByteIdx];
        if(firstV != v && thisLen != 0)
            return Both;
        if(samplesLeft < thisLen)
        {
            // assert(v == uncached_getAt(index));
            return thisState;
        }
        m_cachedSampleOffset += thisLen;
        m_cachedByteIdx++;
    }


    return thisState;
}




