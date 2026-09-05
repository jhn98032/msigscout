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

#include "unpackedbinbuffer.h"

#define MIN_BUFFER_SIZE     2048



UnpackedBinBuffer::UnpackedBinBuffer()
    : m_data(nullptr)
    ,m_count(0)
    ,m_maxSize(0)
{
}

UnpackedBinBuffer::UnpackedBinBuffer(const UnpackedBinBuffer &src)
    : m_data(nullptr)
    ,m_count(0)
    ,m_maxSize(0)
{

    append(src);
}



UnpackedBinBuffer::~UnpackedBinBuffer()
{
    delete [] m_data;
}





void UnpackedBinBuffer::append(const UnpackedBinBuffer &src)
{
    ensureSize(m_count+src.m_count);
    memcpy(m_data+m_count, src.m_data, src.m_count);
    m_count += src.m_count;
}



bool UnpackedBinBuffer::isEmpty() const
{
    return m_count == 0 ? true : false;
}


/**
 * @brief Ensure that the specific number of samples can be held in m_data.
 */
void UnpackedBinBuffer::ensureSize(int s)
{

    if(s >= m_maxSize)
    {
        m_maxSize = std::max(MIN_BUFFER_SIZE, m_maxSize);

        while(s >= m_maxSize)
            m_maxSize *= 2;
        bool *newData = new bool[m_maxSize];
        memcpy(newData, m_data, m_count);
        delete [] m_data;
        m_data = newData;
    }
}


/**
 * @brief Removes items at the start of the buffer.
 * @param count     Number of samples to remove from the beginning.
 */
void UnpackedBinBuffer::trimLeft(int count)
{
    if(count <= 0)
        return;
    count = std::min(m_count, count);
    if(count == 0)
    {
        clear();
        return;
    }
    int newCount = m_count-count;
    m_maxSize = newCount;
    bool *newData = new bool[m_maxSize];
    memcpy(newData, m_data+count, newCount);
    delete [] m_data;
    m_data = newData;
    m_count = newCount;
}


/**
 * @brief Removes items at the end of the buffer.
 * @param count     Number of samples to remove at the end of the buffer.
 */
void UnpackedBinBuffer::trimRight(int count)
{
    m_count -= count;
    if(m_count < 0)
        m_count = 0;
}


void UnpackedBinBuffer::append(bool c)
{
    ensureSize(m_count+1);
    m_data[m_count++] = c;
}


void UnpackedBinBuffer::append(bool c, int count)
{
    for(int i = 0;i < count;i++)
        append(c);
}

size_t UnpackedBinBuffer::getBytesUsed() const
{
    return m_count;
}

size_t UnpackedBinBuffer::getSampleCount() const
{
    return m_count;
}


void UnpackedBinBuffer::clear()
{
    m_count = 0;
}


bool UnpackedBinBuffer::operator [] (int index) const
{
    assert(index < m_count);
    assert(0 <= index);
    return m_data[index];
}


bool UnpackedBinBuffer::getAt(int index) const
{
    assert(index < m_count);
    assert(0 <= index);
    return m_data[index];
}



SigState UnpackedBinBuffer::getSample(size_t firstIdx, size_t lastIdx) const
{
    SigState thisState;
    if(isEmpty())
        return Low;

    const size_t maxIdx = getSampleCount()-1;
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




