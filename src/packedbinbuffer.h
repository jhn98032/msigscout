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

#ifndef PACKEDBINBUFFER_H
#define PACKEDBINBUFFER_H

#include <QVector>

#include "buffer.h"


/**
 * @brief Holds binary values (8 pixels per byte)
 */
class PackedBinBuffer
{
public:
    PackedBinBuffer();
    PackedBinBuffer(const PackedBinBuffer &src);
    virtual ~PackedBinBuffer();

    void append(const PackedBinBuffer &src);
    void append(bool c);
    void append(bool c, int count);
    size_t getSampleCount() const;
    size_t getBytesUsed() const;


    void clear();
    bool operator [] (int index) const;
    bool getAt(int index) const;


    SigState getSample(size_t firstIdx, size_t lastIdx) const;

    void trimLeft(int count);
    void trimRight(int count);


    bool isEmpty() const;


private:
    void ensureSize(int s);

private:
    uint8_t *m_data;
    int m_sampleCount; //!< Number of samples in m_data
    int m_bytesUsed; //!< Number of bytes used in m_data
    int m_maxSize;  //!< Size in bytes of m_data


};




#endif // PACKEDBINBUFFER_H
