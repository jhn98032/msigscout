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

#ifndef HUGERLEBINBUFFER_H
#define HUGERLEBINBUFFER_H

#include <QVector>
#include "buffer.h"


class RleBinBuffer;


/**
 * @brief Holds binary values (RLE encoded in a buffer)
 *
 * Each byte contains the length of a '1' or '0'.
 * The first byte is for '0', the second is for '1', the thirs '0' and so on.
 */
class HugeRleBinBuffer
{
public:
    static const int PAGEBUFFER_SIZE  = 1024;

    struct Page
    {
        uint8_t m_data[PAGEBUFFER_SIZE];
        int16_t m_count; //!< Number of entries in m_data
        SigState m_state; //!< Signal state for the entire page
        int m_sampleCount; //!< number of samples in m_data
        int64_t m_startSampleIndex; //!< The sample start index of the first entry in m_data.
#ifndef NDEBUG
        unsigned int m_magic;
#endif

    public:
        Page(int64_t startSampleIndex);
        Page(const Page &other);
        void trimLeft(int samples);
        void trimRight(int samples);
        void clear();

        void verify() const;
        void verifyFull() const;

        void checkState();

        int64_t getLastSampleIndex() const { return m_startSampleIndex+m_sampleCount-1; }
    };

public:
    HugeRleBinBuffer();
    HugeRleBinBuffer(const HugeRleBinBuffer &src);
    virtual ~HugeRleBinBuffer();

    int getPageCount();
    RleBinBuffer *toRleBinBuffer(int pageIdx);

    void append(const RleBinBuffer &src);
    void append(const HugeRleBinBuffer &src);
    void append(bool c, int count);
    int64_t getSampleCount() const;
    size_t getBytesUsed() const;


    void clear();
    bool operator [] (int64_t index) const;
    bool getAt(int64_t index) const;

    int64_t findValue(int64_t startSampleIdx, bool value, bool searchForward);

    SigState getSample(int64_t firstIdx, int64_t lastIdx) const;

    void trimLeft(int count);
    void trimRight(int count);


    bool isEmpty() const;


private:
    void ensureSize(int s);
    void verify() const;


    int findPageIdx(int64_t sampleIdx) const;
    Page *findPage(int64_t sampleIdx) const;
    Page* addPage();

private:
    mutable int m_cachePageIdx;

    class PageCache
    {
    public:
        Page *m_page;
        int m_dataIdx;
        int m_dataStartSampleIdx;
        bool m_value;

    public:
        PageCache()
        {
            m_page = nullptr;
        }


        bool isHit(int64_t sampleIdx)
        {
            int len = m_page->m_data[m_dataIdx];

            if(m_dataStartSampleIdx <= sampleIdx && sampleIdx < m_dataStartSampleIdx+len)
                return true;
            return false;
        }

        bool getValue() { return m_value; }
        bool isValid()  { return m_page == nullptr ? false : true; }
        void reset() { m_page = nullptr; }
    };
    mutable PageCache m_pageCache;


    Page **m_pages;
    int m_pageCount; //!< Number of pages in m_pages
    int m_maxPages;  //!< Max number of pages that m_pages can hold
    int64_t m_sampleCount; //!< Number of samples

};


//typedef HugeRleBinBuffer BinBuffer;
//typedef PackedBinBuffer BinBuffer;


#endif // HUGERLEBINBUFFER_H
