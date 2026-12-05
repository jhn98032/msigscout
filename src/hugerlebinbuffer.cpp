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

#include "hugerlebinbuffer.h"


#define MIN_BUFFER_SIZE     2048



HugeRleBinBuffer::Page::Page(int64_t startSampleIndex)
    : m_count(0)
    ,m_state(Both)
    ,m_sampleCount(0)
    ,m_startSampleIndex(startSampleIndex)
#ifndef NDEBUG
    ,m_magic(0xdeadbeef)
#endif
{
}



HugeRleBinBuffer::Page::Page(const Page &other)
    :m_state(other.m_state)
    ,m_startSampleIndex(other.m_startSampleIndex)
#ifndef NDEBUG
    ,m_magic(0xdeadbeef)
#endif
{
    memcpy(m_data, other.m_data, other.m_count);
    m_count = other.m_count;
    m_sampleCount = other.m_sampleCount;

}


void HugeRleBinBuffer::Page::verify() const
{
    assert(0 <= m_count);
    assert(m_count <= PAGEBUFFER_SIZE);
    assert(m_magic == 0xdeadbeef);
}

void HugeRleBinBuffer::Page::verifyFull() const
{
    verify();

#ifndef NDEBUG
    // Verify sampleCount
    int sampleCount = 0;
    for(int i = 0;i < m_count;i++)
        sampleCount += m_data[i];
    assert(sampleCount == m_sampleCount);

    // Verify state
    if(m_count > 0)
    {
        SigState state;
        state = m_data[0] > 0 ? Low : High;
        for(int i = 1;i < m_count && state != Both;i++)
        {
            uint8_t len = m_data[i];
            if(len > 0)
            {
                if((i%2) == 0 && state == High)
                    state = Both;
                if((i%2) == 1 && state == Low)
                    state = Both;
            }
        }
        assert(state == m_state);
    }
#endif
}



void HugeRleBinBuffer::Page::checkState()
{
    if(m_count == 0)
        m_state = Both;
    else if(m_count == 1)
        m_state = Low;
    else
    {
        assert(m_data[0] != 0 || m_data[1] != 0);
        int startPos = 0;
        if(m_data[0])
        {
            m_state = Low;
            startPos = 1;
        }
        else
        {
            m_state = High;
            startPos = 2;
        }
        for(int i = startPos;i < m_count;i+=2)
        {
            if(m_data[i])
            {
                m_state = Both;
                return;
            }
        }
    }

}

void HugeRleBinBuffer::Page::clear()
{
    m_state = Both;
    m_count = 0;
    m_sampleCount = 0;
}


void HugeRleBinBuffer::Page::trimLeft(int count)
{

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
                {
                    i--;
                    m_data[i] = 0;
                }
                int newStartIdx = i;
                int newCount = m_count-newStartIdx;

                uint8_t *newData = new uint8_t[m_count];
                m_count = newCount;
                memcpy(newData, m_data+newStartIdx, m_count);
                memcpy(m_data, newData, m_count);
                delete [] newData;

                m_startSampleIndex += newStartIdx;
            }
            if(m_state == Both)
                checkState();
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

void HugeRleBinBuffer::Page::trimRight(int count)
{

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
            if(m_state == Both)
                checkState();
            return;
        }
        else
        {
            count -= (*lastEntry);
            (*lastEntry) = 0;
        }

    }
    checkState();

}


//-------------------------------------------------------------------
//
//
//
//
//
//-------------------------------------------------------------------


HugeRleBinBuffer::HugeRleBinBuffer()
    : m_pages(nullptr)
    ,m_pageCount(0)
    ,m_maxPages(0)
    ,m_sampleCount(0)

{
    m_cachePageIdx = 0;

}

HugeRleBinBuffer::HugeRleBinBuffer(const HugeRleBinBuffer &src)
    : m_pages(nullptr)
    ,m_pageCount(0)
    ,m_maxPages(0)
    ,m_sampleCount(0)
{
    m_cachePageIdx = 0;

    append(src);
}


HugeRleBinBuffer::~HugeRleBinBuffer()
{
    for(int i = 0;i < m_pageCount;i++)
    {
        Page *page = m_pages[i];
        delete page;
    }
    delete [] m_pages;
}




int HugeRleBinBuffer::getPageCount()
{
    return m_pageCount;
}


RleBinBuffer *HugeRleBinBuffer::toRleBinBuffer(int pageIdx)
{
    RleBinBuffer *buff = new RleBinBuffer();
    assert(0 <= pageIdx);
    assert(pageIdx < m_pageCount);

    const Page *page = m_pages[pageIdx];
    bool v = false;
    for(int i = 0;i < page->m_count;i++)
    {
        int len = page->m_data[i];
        buff->append(v, len);
        v = v ? false : true;
    }
    return buff;
}



void HugeRleBinBuffer::append(const RleBinBuffer &src)
{
    ensureSize(m_pageCount+(src.m_count/HugeRleBinBuffer::PAGEBUFFER_SIZE)+2);

    if(m_pageCount > 0)
    {
        Page *lastPage = m_pages[m_pageCount-1];
        // Add zero '1' entry if needed on the last page
        if(lastPage->m_count%2 != 0)
            lastPage->m_data[lastPage->m_count++] = 0;

    }

    const uint8_t *src_data = src.m_data;
    int src_len = src.m_count;

    if(m_pageCount > 0)
    {
        Page *lastPage = m_pages[m_pageCount-1];
        if(lastPage->m_count < HugeRleBinBuffer::PAGEBUFFER_SIZE)
        {
            int pageLen = std::min(PAGEBUFFER_SIZE-lastPage->m_count, src_len);
            memcpy(lastPage->m_data + lastPage->m_count, src_data, pageLen);
            for(int i = 0;i < pageLen;i++)
                lastPage->m_sampleCount += src_data[i];
            lastPage->m_count += pageLen;
            src_data += pageLen;
            src_len -= pageLen;

            //lastPage->verify();
            lastPage->checkState();
        }
    }


    while(src_len > 0)
    {
        // Create the package
        Page *page = addPage();
        int pageLen = std::min((int)HugeRleBinBuffer::PAGEBUFFER_SIZE, src_len);
        memcpy(page->m_data, src_data, pageLen);
        page->m_count = pageLen;

        // Set the m_sampleCount and m_state
        page->m_state = src_data[0] > 0 ? Low : High;
        page->m_sampleCount = src_data[0];
        int i;
        for(i = 1;i < pageLen;i++)
        {
            uint8_t len = src_data[i];
            if(len > 0)
            {
                if((i%2) == 1 && page->m_state == Low)
                {
                    page->m_state = Both;
                    break;
                }
                if((i%2) == 0 && page->m_state == High)
                {
                    page->m_state = Both;
                    break;
                }
            }
            page->m_sampleCount += len;
        }
        for(;i < pageLen;i++)
        {
            uint8_t len = src_data[i];
            page->m_sampleCount += len;
        }
        page->verifyFull();

        // Update the amount of data still left
        src_data += pageLen;
        src_len -= pageLen;
    }

    m_sampleCount += src.m_sampleCount;
}



void HugeRleBinBuffer::append(const HugeRleBinBuffer &src)
{
    ensureSize(m_pageCount+src.m_pageCount+2);
    if(m_pageCount == 0)
    {
        for(int i = 0;i < src.m_pageCount;i++)
        {
            const Page *srcPage = src.m_pages[i];
            Page *newPage = new Page(*srcPage);
            m_pages[m_pageCount++] = newPage;
        }
    }
    else
    {
        Page *lastPage = m_pages[m_pageCount-1];
        // Add zero '1' entry if needed on the last page
        if(lastPage->m_count%2 != 0)
        {
            lastPage->m_data[lastPage->m_count++] = 0;
        }


        // Append the other pages
        for(int i = 0;i < src.m_pageCount;i++)
        {
            const Page *page = src.m_pages[i];
            m_pages[m_pageCount++] = new Page(*page);
        }

    }

    m_sampleCount += src.m_sampleCount;
}



bool HugeRleBinBuffer::isEmpty() const
{
    if(m_pageCount == 0)
        return true;
    return false;
}


/**
 * @brief Ensure that the specific number of pages can be held in m_data.
 */
void HugeRleBinBuffer::ensureSize(int wantedPageCount)
{

    if(wantedPageCount >= m_maxPages)
    {
        m_maxPages = std::max(MIN_BUFFER_SIZE, m_maxPages);

        while(wantedPageCount >= m_maxPages)
            m_maxPages *= 2;
        Page **newData = new Page*[m_maxPages];
        memcpy(newData, m_pages, m_pageCount*sizeof(Page*));
        delete [] m_pages;
        m_pages = newData;
    }
}


/**
 * @brief Removes items at the start of the buffer.
 * @param count     Number of samples to remove from the beginning.
 */
void HugeRleBinBuffer::trimLeft(int count)
{
    m_pageCache.reset();
    // Reset cache
    if(count <= 0)
        return;
    if(m_sampleCount <= count)
    {
        clear();
        return;
    }


    // Remove from pages
    int firstPageIdx = 0;
    while(count > 0)
    {
        Page *firstPage = m_pages[firstPageIdx];
        if(firstPage->m_sampleCount > count)
        {
            firstPage->trimLeft(count);
            //firstPage->verify();
            break;
        }
        else
        {
            count -= firstPage->m_sampleCount;
            firstPageIdx++;
        }
    }

    // Removed pages in the front
    if(firstPageIdx != 0)
    {
        for(int i = 0;i < firstPageIdx;i++)
        {
            Page *page = m_pages[i];
            delete page;
        }
        //
        Page **newData = new Page*[m_maxPages];
        m_pageCount -= firstPageIdx;
        memcpy(newData, m_pages+firstPageIdx, m_pageCount*sizeof(Page*));
        delete [] m_pages;
        m_pages = newData;
    }

    // Update the start sample index in all pages
    m_sampleCount = 0;
    for(int i = 0;i < m_pageCount;i++)
    {
        Page *page = m_pages[i];
        page->m_startSampleIndex = m_sampleCount;
        m_sampleCount += page->m_sampleCount;
    }

    verify();
    return;
}


/**
 * @brief Removes items at the end of the buffer.
 * @param count     Number of samples to remove at the end of the buffer.
 */
void HugeRleBinBuffer::trimRight(int count)
{
    // Reset cache
    if(count <= 0)
        return;
    if(m_sampleCount <= count)
    {
        clear();
        return;
    }
    m_sampleCount -= count;


    while(count > 0)
    {
        Page *lastPage = m_pages[m_pageCount-1];

        if(lastPage->m_sampleCount > count)
        {
            lastPage->trimRight(count);
            break;
        }
        else
        {
            count -= lastPage->m_sampleCount;
            delete lastPage;
            m_pageCount--;
        }
    }


    verify();
}


HugeRleBinBuffer::Page* HugeRleBinBuffer::addPage()
{
    ensureSize(m_pageCount+1);

    Page* lastPage;
    if(m_pageCount == 0)
        lastPage = new Page(0);
    else
    {
        int64_t sampleIdx = m_pages[m_pageCount-1]->m_startSampleIndex + m_pages[m_pageCount-1]->m_sampleCount;
        lastPage = new Page(sampleIdx);
    }
    m_pages[m_pageCount++] = lastPage;

    return lastPage;
}




void HugeRleBinBuffer::append(bool c, int count)
{
    Page *lastPage;

    m_sampleCount+=count;

    // Get the last page
    if(m_pageCount == 0)
        lastPage = addPage();
    else
        lastPage = m_pages[m_pageCount-1];

    //
    while(count  > 0)
    {

        if(lastPage->m_count == 0)
        {
            lastPage->m_data[lastPage->m_count++] = 0;
        }

        // Is the last entry the same level as the one we want to add?
        if(((!c) && lastPage->m_count%2 == 1) ||
            ((c) && lastPage->m_count%2 == 0) )
        {
            uint8_t *lastEntry = &lastPage->m_data[lastPage->m_count-1];
            int spaceLeft = 0xff-(*lastEntry);
            if(spaceLeft)
            {
                if(spaceLeft > count)
                    spaceLeft = count;
                (*lastEntry) += spaceLeft;
                lastPage->m_sampleCount += spaceLeft;
                count -= spaceLeft;

                //
                if((lastPage->m_state == High && (!c)) || (lastPage->m_state == Low && (c)))
                    lastPage->m_state = Both;
                else if(c)
                    lastPage->m_state = High;
                else
                    lastPage->m_state = Low;

            }
            else // Add a 0 count
            {
                if(lastPage->m_count == PAGEBUFFER_SIZE)
                {
                    lastPage = addPage();
                }
                lastPage->m_data[lastPage->m_count++] = 0;
            }
        }
        else
        {
            if(lastPage->m_count == PAGEBUFFER_SIZE)
            {
                lastPage = addPage();
            }

            // Add a new entry add as much as possible to that entry
            int spaceLeft2 = 0xff;
            if(spaceLeft2 > count)
                spaceLeft2 = count;
            lastPage->m_data[lastPage->m_count++] = spaceLeft2;
            lastPage->m_sampleCount+=spaceLeft2;
            count -= spaceLeft2;

            if((lastPage->m_state == High && (!c)) || (lastPage->m_state == Low && (c)))
                lastPage->m_state = Both;
            else if(c)
                lastPage->m_state = High;
            else
                lastPage->m_state = Low;
        }
    }
}



size_t HugeRleBinBuffer::getBytesUsed() const
{
    /*
    int count = 0;
    for(int i = 0;i < m_pageCount;i++)
    {
        count += m_pages[i]->m_count;
    }
    return count;
*/
    return m_pageCount*sizeof(Page);
}

int64_t HugeRleBinBuffer::getSampleCount() const
{
    return m_sampleCount;
}


void HugeRleBinBuffer::clear()
{
    m_pageCache.reset();
    for(int i = 0;i < m_pageCount;i++)
    {
        Page *page = m_pages[i];
        delete page;
    }
    delete [] m_pages;
    m_pages = nullptr;
    m_pageCount = 0;
    m_sampleCount = 0;
    m_maxPages = 0;
}


bool HugeRleBinBuffer::operator [] (int64_t index) const
{
    return getAt(index);
}

void HugeRleBinBuffer::verify() const
{
#ifndef NDEBUG
    size_t totSamples = 0;
    for(int i = 0;i < m_pageCount;i++)
    {
        totSamples += m_pages[i]->m_sampleCount;
    }
    assert((size_t)m_sampleCount == totSamples);
    assert(0 <= m_pageCount);
    assert(0 <= m_maxPages);
    assert(m_pageCount <= m_maxPages);

#endif
}


int HugeRleBinBuffer::findPageIdx(int64_t sampleIdx) const
{
    assert(sampleIdx < m_sampleCount);
    assert(0 <= sampleIdx);
    int minIdx = 0;
    int maxIdx = m_pageCount-1;

    if(sampleIdx == 0)
    {
        m_cachePageIdx = 0;
        return 0;
    }

    // Check last page looked like
    if(0 <= m_cachePageIdx)
    {
        for(int i = 0;i < 2 && m_cachePageIdx < m_pageCount;i++)
        {
            Page *page = m_pages[m_cachePageIdx];
            if(page->m_startSampleIndex <= sampleIdx)
            {
                if(sampleIdx < page->m_startSampleIndex+page->m_sampleCount)
                {
                    return m_cachePageIdx;
                }
                else
                {
                    m_cachePageIdx++;
                    minIdx = m_cachePageIdx;
                }
            }
            else
            {
                maxIdx = m_cachePageIdx;
                break;
            }
        }
    }
    else
    { assert(0); }

    while(minIdx <= maxIdx)
    {
        if((maxIdx-minIdx) <= 1)
        {
            Page *page = m_pages[minIdx];
            if(page->m_startSampleIndex <= sampleIdx && sampleIdx < page->m_startSampleIndex+page->m_sampleCount)
            {
                m_cachePageIdx = minIdx;
                return minIdx;
            }
            minIdx++;
        }
        else
        {
            int pivotIdx = (maxIdx+minIdx)/2;
            Page *page = m_pages[pivotIdx];
            if(page->m_startSampleIndex <= sampleIdx)
                minIdx = pivotIdx;
            else
                maxIdx = pivotIdx-1;
        }
    }
    assert(0);
    return -1;
}

HugeRleBinBuffer::Page *HugeRleBinBuffer::findPage(int64_t sampleIdx) const
{
    int idx = findPageIdx(sampleIdx);
    if(idx == -1)
        return nullptr;
    return m_pages[idx];
}


bool HugeRleBinBuffer::getAt(int64_t sampleIdx) const
{
    assert(sampleIdx < m_sampleCount);
    assert(0 <= sampleIdx);
    assert(m_pageCount > 0);

    if(m_pageCache.isValid())
    {
        if(m_pageCache.isHit(sampleIdx))
            return m_pageCache.getValue();
    }

    Page *page = findPage(sampleIdx);
    if(page == nullptr)
        return false;

    int64_t startSampleIdx = page->m_startSampleIndex;
    for( int i = 0;i < page->m_count;i++)
    {
        bool v = (i%2) ? true : false;
        int len = page->m_data[i];
        if(sampleIdx < startSampleIdx+len)
        {
            m_pageCache.m_page = page;
            m_pageCache.m_dataIdx = i;
            m_pageCache.m_dataStartSampleIdx = startSampleIdx;
            m_pageCache.m_value = v;
            return v;
        }
        startSampleIdx += len;
    }
    assert(0);
    return false;
}





int64_t HugeRleBinBuffer::findValue(int64_t startSampleIdx, bool value, bool searchForward)
{
    //const int64_t origStartSampleIdx = startSampleIdx;
    if(isEmpty())
        return -1;

    const int64_t maxIdx = getSampleCount()-1;
    startSampleIdx = std::max(0L, std::min(startSampleIdx,maxIdx));


    // Find page
    int pageIdx = findPageIdx(startSampleIdx);
    if(pageIdx < 0)
        return -1;
    Page *page = m_pages[pageIdx];

    // Find byte in Page
    int byteIdx = -1;
    int64_t pageSampleIdx = page->m_startSampleIndex;
    for( int i = 0;i < page->m_count;i++)
    {
        int len = page->m_data[i];
        if(len == 0)
            continue;
        if(startSampleIdx < pageSampleIdx+len)
        {
            byteIdx = i;
            break;
        }
        pageSampleIdx += len;
    }
    page->verify();

    if(searchForward)
    {
        for(;pageIdx < m_pageCount;pageIdx++)
        {
            page = m_pages[pageIdx];
            for(int i = byteIdx;i < page->m_count;i++)
            {
                int len = page->m_data[i];
                if(len == 0)
                    continue;
                bool v = (i%2) ? true : false;
                if(v == value)
                {
                    return std::max(startSampleIdx, pageSampleIdx);
                }
                pageSampleIdx += len;
            }
            byteIdx = 0;
        }
    }
    else
    {
        do
        {

            for(int i = byteIdx;i >= 0;i--)
            {
                assert(i != 0 || pageSampleIdx == page->m_startSampleIndex);
                int len = page->m_data[i];
                if(len != 0)
                {
                    bool v = (i%2) ? true : false;
                    if(v == value)
                    {
                        return std::max(startSampleIdx, pageSampleIdx+len-1);
                    }
                }
                if(i > 0)
                    pageSampleIdx -= page->m_data[i-1];
            }
            pageIdx--;
            if(pageIdx >= 0)
            {
                page = m_pages[pageIdx];

                assert(pageSampleIdx == page->m_startSampleIndex+page->m_sampleCount);

                byteIdx = page->m_count-1;
                pageSampleIdx -= page->m_data[page->m_count-1];
            }

        }
        while(pageIdx >= 0);

    }

    return -1;
}



SigState HugeRleBinBuffer::getSample(int64_t firstSampleIdx, int64_t lastSampleIdx) const
{

    if(isEmpty())
        return Low;

    const int64_t maxIdx = getSampleCount()-1;
    firstSampleIdx = std::min(firstSampleIdx,maxIdx);
    lastSampleIdx = std::min(lastSampleIdx,maxIdx);

    // Find first page
    int pageIdx = findPageIdx(firstSampleIdx);
    if(pageIdx < 0)
        return Both;
    Page *page = m_pages[pageIdx];
    int64_t startSampleIdx = page->m_startSampleIndex;

    // Get first sample
    bool firstV = false;
    int byteIndex = -1;
    for( int i = 0;i < page->m_count;i++)
    {
        bool v = (i%2) ? true : false;
        int len = page->m_data[i];
        if(firstSampleIdx < startSampleIdx+len)
        {
            assert(startSampleIdx <= firstSampleIdx && firstSampleIdx < startSampleIdx+len);
            firstV = v;
            byteIndex = i;
            break;
        }
        startSampleIdx += len;
    }
    assert(byteIndex != -1);

    while(1)
    {
        for( int i = byteIndex;i < page->m_count;i++)
        {
            int len = page->m_data[i];
            if(len == 0)
                continue;
            bool v = (i%2) ? true : false;
            if(v != firstV)
                return Both;
            if(lastSampleIdx < startSampleIdx+len )
            {
                return firstV ? High : Low;
            }
            startSampleIdx += len;
        }
        byteIndex = 0;
        pageIdx++;
        assert(pageIdx < m_pageCount);
        page = m_pages[pageIdx];

        // Fast forward if the entire Page is inside the sample range we look in
        while(page->getLastSampleIndex() < lastSampleIdx)
        {
            if(page->m_state == Both)
                return Both;
            if(page->m_state == Low && firstV == true)
                return Both;
            if(page->m_state == High && firstV == false)
                return Both;
            pageIdx++;
            assert(pageIdx < m_pageCount);
            page = m_pages[pageIdx];
        }
        startSampleIdx = page->m_startSampleIndex;
    }
    assert(0);
    return Both;
}




