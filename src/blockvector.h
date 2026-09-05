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

#ifndef BLOCKVECTOR_H
#define BLOCKVECTOR_H


/**
 * @brief Stores fixed size blocks of data.
 */
class BlockVector
{
public:
    BlockVector(int blockSize);
    BlockVector(const BlockVector &other);
    virtual ~BlockVector();


    void clear();
    bool isEmpty() const;

    void *last() const;
    void *first() const;

    void append(void *data);

    void *getAt(int idx) const;

    int size() const;

    BlockVector mid(int startIdx, int count = -1);


    BlockVector &operator =(const BlockVector &other);
    void *operator [] (int idx) const;


private:
    void ensureSize(int entries);

private:
    int m_blockSize;    //!< Size of each entry in bytes
    char *m_data;
    int m_count;   //!< Number of entries used.
    int m_maxEntries;   //!< Max number of entries that m_data can hold
};

#endif // BLOCKVECTOR_H
