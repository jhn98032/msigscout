#include "blockvector.h"

#include <algorithm>

#include <cstring>
#include <cassert>

#define MIN_SIZE 8


BlockVector::BlockVector(int blockSize)
    : m_blockSize(blockSize)
    ,m_data(nullptr)
    ,m_count(0)
,m_maxEntries(0)
{


}

BlockVector::BlockVector(const BlockVector &other)
    : m_blockSize(other.m_blockSize)
    ,m_data(nullptr)
    ,m_count(0)
    ,m_maxEntries(0)
{
    m_maxEntries = other.m_maxEntries;
    m_count = other.m_count;
    m_data = new char[other.m_maxEntries*other.m_blockSize];
    memcpy(m_data, other.m_data, other.m_blockSize*other.m_count);

}

BlockVector::~BlockVector()
{
    if(m_data)
        delete [] m_data;
}




void BlockVector::clear()
{
    m_count = 0;
}


bool BlockVector::isEmpty() const
{
    return m_count == 0 ? true : false;

}


void *BlockVector::last() const
{
    if(m_count == 0)
        return nullptr;
    return getAt(m_count-1);
}

void *BlockVector::first() const
{
    if(m_count == 0)
        return nullptr;
    return getAt(0);
}

void BlockVector::append(void *data)
{
    ensureSize(m_count+1);
    memcpy(m_data+(m_count*m_blockSize), data, m_blockSize);
    m_count++;
}

void *BlockVector::getAt(int idx) const
{
    assert(0 <= idx );
    assert(idx < m_count);
    return &m_data[idx*m_blockSize];
}


int BlockVector::size() const
{
    return m_count;
}

BlockVector BlockVector::mid(int startIdx, int count)
{
    if(count < 0)
        count = m_count-startIdx;
    assert(count+startIdx <= m_count);

    BlockVector b(m_blockSize);
    b.ensureSize(count);
    memcpy(b.m_data,&m_data[startIdx*m_blockSize],  (count*m_blockSize));
    b.m_count = count;
    return b;
}

BlockVector &BlockVector::operator =(const BlockVector &other)
{
    if(m_data)
        delete [] m_data;
    m_maxEntries = other.m_maxEntries;
    m_blockSize = other.m_blockSize;
    m_count = other.m_count;
    m_data = new char[other.m_maxEntries*other.m_blockSize];
    memcpy(m_data, other.m_data, other.m_blockSize*other.m_count);

    return *this;
}



void *BlockVector::operator [] (int idx) const
{
    return getAt(idx);
}


void BlockVector::ensureSize(int entries)
{
    if(entries > m_maxEntries)
    {
        int newSize =  std::max(MIN_SIZE, m_maxEntries*2);
        while(entries > newSize)
            newSize *= 2;
        char *newData;
        newData = new char[newSize*m_blockSize];
        memcpy(newData, m_data, m_count*m_blockSize);
        if(m_data)
            delete [] m_data;
        m_data = newData;
        m_maxEntries = newSize;
    }

}



