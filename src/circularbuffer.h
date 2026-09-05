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

#ifndef CIRCULARBUFFER_H
#define CIRCULARBUFFER_H

#include <assert.h>
#include <cstdio>
#include <algorithm>


template <typename T> class CircularBuffer
{
public:
    static const int MIN_SIZE = 2048;

public:
    CircularBuffer();
    CircularBuffer(const CircularBuffer &other);
    virtual ~CircularBuffer();

    void clear();

    size_t getTotalMemory() const { return size()*sizeof(T); }

    void append(T c);

    void removeFirst();
    void removeFirst(int count);
    void removeLast(int count);

    T& operator[](int index) const;
    T& getAt(int index) const;
    T& getLast();
    T& getFirst();

    T& operator[] (int index) { return getAt(index); }

    bool isEmpty() const { return m_firstIdx == m_nextIdx ? true : false; }
    int getSize() const;
    int size() const { return getSize();}
public:
    void ensureSize(int size);


public:

    T *m_buffer;
    int m_bufferSize;
    int m_firstIdx;
    int m_nextIdx;


};



template <typename T>
T& CircularBuffer<T>::operator[](int index) const
{
    assert(0 <= index);
    assert(index < m_bufferSize);
    return getAt(index);
}


template <typename T> CircularBuffer<T>::CircularBuffer()
    : m_buffer(nullptr)
    ,m_bufferSize(0)
    ,m_firstIdx(0)
    ,m_nextIdx(0)
{
}


template <typename T> CircularBuffer<T>::CircularBuffer(const CircularBuffer &other)
    : m_buffer(nullptr)
    ,m_bufferSize(other.m_bufferSize)
    ,m_firstIdx(other.m_firstIdx)
    ,m_nextIdx(other.m_nextIdx)
{
    m_buffer = new T[other.m_bufferSize];
    memcpy(m_buffer, other.m_buffer, other.m_bufferSize);

}

template <typename T> CircularBuffer<T>::~CircularBuffer()
{
    delete [] m_buffer;
}



template <typename T>
void  CircularBuffer<T>::clear()
{
    delete [] m_buffer;
    m_buffer = nullptr;
    m_bufferSize = 0;
    m_firstIdx = 0;
    m_nextIdx = 0;

}



template <typename T>
void  CircularBuffer<T>::ensureSize(int size)
{
    T *newBuffer = new T[size];
    int bytesUsed = getSize();
    if(bytesUsed)
    {
        if(m_firstIdx <= m_nextIdx)
        {
            memcpy(newBuffer, &m_buffer[m_firstIdx], bytesUsed*sizeof(T));
        }
        else
        {
            int part1size = (m_bufferSize-m_firstIdx);
            memcpy(newBuffer, &m_buffer[m_firstIdx], part1size*sizeof(T));
            int part2size = m_nextIdx;
            memcpy(newBuffer+part1size, &m_buffer[0], part2size*sizeof(T));
            assert(part1size+part2size == bytesUsed);
        }
    }
    delete [] m_buffer;
    m_buffer = newBuffer;
    m_bufferSize = size;
    m_firstIdx = 0;
    m_nextIdx = bytesUsed;

}

template <typename T>
int CircularBuffer<T>::getSize() const
{
    if(m_firstIdx <= m_nextIdx)
        return m_nextIdx-m_firstIdx;
    return m_nextIdx+(m_bufferSize-m_firstIdx);
}


template <typename T>
void CircularBuffer<T>::append(T c)
{
    if(m_bufferSize == 0)
        ensureSize(MIN_SIZE);

    int nextIdx = (m_nextIdx+1)%m_bufferSize;
    if(nextIdx == m_firstIdx)
    {
        ensureSize(m_bufferSize + std::min(2*1024*1024, m_bufferSize));
        nextIdx = (m_nextIdx+1)%m_bufferSize;
    }
    m_buffer[m_nextIdx] = c;
    m_nextIdx = nextIdx;
}


template <typename T>
void CircularBuffer<T>::removeFirst()
{
    assert(isEmpty() == false);
    m_firstIdx = (m_firstIdx+1)%m_bufferSize;
}

template <typename T>
void CircularBuffer<T>::removeFirst(int count)
{
    assert(count <= getSize());
    m_firstIdx = (m_firstIdx+count)%m_bufferSize;
}

template <typename T>
void CircularBuffer<T>::removeLast(int count)
{
    assert(count <= getSize());
    if(count > m_nextIdx)
        m_nextIdx += m_bufferSize;
    m_nextIdx -= count;
}



template <typename T>
T& CircularBuffer<T>::getLast()
{
    assert(m_firstIdx != m_nextIdx);
    int lastIdx;
    if(m_nextIdx == 0)
        lastIdx = m_bufferSize-1;
    else
        lastIdx = m_nextIdx-1;

    return m_buffer[lastIdx];
}


template <typename T>
T& CircularBuffer<T>::getFirst()
{
    assert(m_firstIdx != m_nextIdx);
    return m_buffer[m_firstIdx];
}


template <typename T>
T& CircularBuffer<T>::getAt(int index) const
{
    assert(index < getSize());
    int idx = (index+m_firstIdx)%m_bufferSize;
    return m_buffer[idx];
}



#endif // CIRCULARBUFFER_H
