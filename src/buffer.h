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

#ifndef BUFFER_H
#define BUFFER_H

#include <QVector>


enum SigState { Low = 0, High, Both, None } ;

class HugeRleBinBuffer;

/**
 * @brief Holds binary values (RLE encoded in a buffer)
 *
 * Each byte contains the length of a '1' or '0'.
 * The first byte is for '0', the second is for '1', the thirs '0' and so on.
 */
class RleBinBuffer
{
public:
    RleBinBuffer();
    RleBinBuffer(const RleBinBuffer &src);
    virtual ~RleBinBuffer();

    void append(const RleBinBuffer &src);
    void append(bool c);
    void append(bool c, int count);
    int64_t getSampleCount() const;
    size_t getBytesUsed() const;


    void clear(bool freeMem = true);
    bool operator [] (int index) const  { return getAt(index); }
    bool getAt(int index) const;


    SigState getSample(int64_t firstIdx, int64_t lastIdx) const;

    void trimLeft(int count);
    void trimRight(int count);

    void swap(RleBinBuffer &other);


    bool isEmpty() const;

    void appendRleBuffer(uint8_t *data, int count, int sampleCount);

    uint8_t *getBuffer(int *byteCount) { *byteCount = m_count; return m_data; }
private:
    void ensureSize(int s);
    void verify() const;
    bool uncached_getAt(int index) const;

private:
    uint8_t *m_data;
    int m_count; //!< Number of bytes used in m_data
    int m_maxSize;  //!< Size in bytes of m_data
    int m_sampleCount; //!< Number of samples

    mutable int m_cachedByteIdx;
    mutable int m_cachedSampleOffset;

    friend HugeRleBinBuffer;
};


#include "hugerlebinbuffer.h"
#include "unpackedbinbuffer.h"
#include "packedbinbuffer.h"

typedef RleBinBuffer BinBuffer;
//typedef PackedBinBuffer BinBuffer;


#endif // BUFFER_H
