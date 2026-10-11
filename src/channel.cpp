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

#include "channel.h"

#include "decoder.h"

#include <cmath>

//--------------------------------------------------------------------------
//
//
//
//--------------------------------------------------------------------------

GenericChannel::GenericChannel()
    : m_channelHeight(10)
{
}


void GenericChannel::setChannelHeight(int height)
{
    if(height < getMinChannelHeight())
        return;

    m_channelHeight = height;
}


int GenericChannel::getChannelHeight() const
{
    return m_channelHeight;
}



//--------------------------------------------------------------------------
//
//
//
//--------------------------------------------------------------------------


DigitalChannel::DigitalChannel(int64_t origoSampleIdx)
    : m_sampleRate(0)
    , m_origoIdx(origoSampleIdx)
{

}



void DigitalChannel::append(const RleBinBuffer &src)
{
    m_data.append(src);

    emit onNewData();
}


void DigitalChannel::appendSample(bool v)
{
    m_data.append(v, 1);
}

int64_t DigitalChannel::getSampleCount() const
{
    return m_data.getSampleCount();
}


void DigitalChannel::clear()
{
    m_data.clear();
}

size_t DigitalChannel::getTotalMemory() const
{
    return m_data.getBytesUsed();
}


void DigitalChannel::trimLeft(MTime firstT)
{
    int64_t count = firstT.multiplyToInt(getSampleRate())-m_origoIdx;
    m_data.trimLeft(count);
    m_origoIdx += count;
}

void DigitalChannel::trimRight(MTime lastT)
{
    int64_t keepCount = lastT.multiplyToInt(getSampleRate());
    int64_t toRemove = getLastValidIdx() - keepCount;
    if(toRemove > 0)
    m_data.trimRight(toRemove);

}






SigState DigitalChannel::getSample(int64_t firstIdx, int64_t lastIdx)
{
    assert(firstIdx < 2*1024*1024*1024LL);
    assert(lastIdx < 2*1024*1024*1024LL);
    firstIdx -= m_origoIdx;
    lastIdx -= m_origoIdx;
    return m_data.getSample(firstIdx, lastIdx);
}

int64_t DigitalChannel::getSampleIndexAtTime(MTime t)
{
    int64_t sampleIdx = t.multiplyToInt(getSampleRate());
    return sampleIdx;
}


bool DigitalChannel::getSampleAtTime(MTime t)
{
    int64_t sampleIdx = getSampleIndexAtTime(t);
    if(m_origoIdx <= sampleIdx && sampleIdx < m_origoIdx+getSampleCount())
        return getSample(sampleIdx);
    return false;
}

MTime DigitalChannel::getSampleT(int64_t sampleIdx) const
{
    return MTime(sampleIdx,m_sampleRate);
}



bool DigitalChannel::getSample(int64_t idx)
{
    assert(idx < 2*1024*1024*1024LL);
    assert(m_origoIdx <= idx);
    idx -= m_origoIdx;
    if(idx < m_data.getSampleCount())
        return m_data[idx];
    return 0;
}




/**
 * @brief Returns the number of samples per second.
 */
int64_t DigitalChannel::getSampleRate() const
{
    return m_sampleRate;
}

/**
 * @brief Sets the number of samples per second.
 */
void DigitalChannel::setSampleRate(int64_t sampleRate)
{
    m_sampleRate = sampleRate;
}


/**
 * @brief Searches for a specific value starting from a specific sample.
 * @return The sample index of the first sample with the wanted value (or -1 if no found).
*/
int64_t DigitalChannel::findValue(int64_t startSampleIdx, bool wantedValue)
{
    assert(m_origoIdx <= startSampleIdx && startSampleIdx < m_origoIdx+getSampleCount());
    startSampleIdx -= m_origoIdx;
    int64_t offset = m_data.findValue(startSampleIdx, wantedValue, true);
    if(offset == -1)
        return -1;
    assert(startSampleIdx <= offset);

    return m_origoIdx+offset;
}


/**
 * @brief Searches for change in value starting from a specific sample.
 * @param newValue      Will contain the new value.
 * @return The sample index of the first sample with different value (or -1 if no found).
*/
int64_t DigitalChannel::findValueChange(int64_t startSampleIdx, bool searchForward, bool *newValue)
{
    assert(m_origoIdx <= startSampleIdx && startSampleIdx < m_origoIdx+getSampleCount());
    startSampleIdx -= m_origoIdx;

    bool pivotV = m_data[startSampleIdx];
    int64_t offset = 0;
    if(searchForward)
    {
        offset = m_data.findValue(startSampleIdx+1, !pivotV, searchForward);
    }
    else
    {
        offset = m_data.findValue(startSampleIdx-1, !pivotV, searchForward);
    }
    if(offset == -1)
        return -1;
    if(newValue)
        *newValue = m_data[offset];
    return m_origoIdx+offset;
}


//--------------------------------------------------------------------------
//
//
//
//--------------------------------------------------------------------------

DecodeChannel::DecodeChannel(Decoder *decoder)
    : m_decoder(decoder)
    ,m_data(sizeof(Section)-MAX_DECODER_DATALEN+decoder->getBlockDataSize())
    ,m_sampleRate(0)
{



}

void DecodeChannel::addSection(int64_t startIdx, int durationSamples, void *data, int dataLen)
{
    Section s;
    assert(durationSamples > 0);
    assert(dataLen == m_decoder->getBlockDataSize());
    assert(m_sampleRate != 0);

/*
    if(!m_data.isEmpty())
    {
        Section *last = (Section *)m_data.last();
        int64_t lastEndIdx = last->startIdx + last->duration-1;
        if(lastEndIdx < startIdx)
        {
            s.startIdx = lastEndIdx;
            s.duration = startIdx-lastEndIdx;
            memcpy(s.customData, m_decoder->getEmptyData(), m_decoder->getBlockDataSize());
            m_data.append(&s);
        }
    }
*/

    s.startIdx = startIdx;
    s.duration = durationSamples;
    memcpy(s.customData, data, dataLen);
    m_data.append(&s);

    emit onNewData();
}

void DecodeChannel::clear()
{
    m_data.clear();
}


int64_t DecodeChannel::getSampleCount() const
{
    int sectCount = getSectionCount();
    if(sectCount == 0)
        return 0;
    int64_t start = 0, end = 0;
    getSection(0, &start, nullptr);
    getSection(sectCount-1, nullptr, &end);
    return end-start+1;
}


MTime DecodeChannel::getFirstSampleT() const
{
    if(m_data.isEmpty())
        return MTime::zero();
    return MTime(getSectionAt(0)->startIdx, m_sampleRate);
}



void DecodeChannel::trimLeft(MTime firstT)
{
    int startIdx = findSectionByTime(firstT);
    startIdx = std::max(startIdx - 1, 0);

    int firstIdx = -1;
    for(int idx = startIdx; idx < m_data.size();idx++)
    {

        Section *sect = ( Section *)m_data[idx];

        if(firstT < MTime(sect->startIdx, m_sampleRate))
        {
            firstIdx = std::max(0, idx-1);
            break;
        }
    }
    if(firstIdx < 0)
        clear();
    else
        m_data = m_data.mid(firstIdx);
}


void DecodeChannel::trimRight(MTime lastT)
{
    int startIdx = findSectionByTime(lastT);
    startIdx = std::max(startIdx - 1, 0);

    int lastIdx = -1;
    for(int idx = startIdx; idx < m_data.size();idx++)
    {

        Section *sect = (Section *)m_data[idx];

        if(lastT < MTime(sect->startIdx, m_sampleRate))
        {
            lastIdx = idx-1;
            break;
        }
    }
    if(lastIdx <= 0)
        clear();
    else
        m_data = m_data.mid(0, lastIdx+1);
}


MTime DecodeChannel::getTotalDuration() const
{
    if(m_data.isEmpty())
        return MTime::zero();
    int64_t t1 = ((const Section*)m_data.first())->startIdx;
    int64_t t2 = ((const Section*)m_data.last())->startIdx + ((const Section*)m_data.last())->duration;
    return MTime(t2-t1, m_sampleRate);
}


size_t DecodeChannel::getTotalMemory() const
{
    return m_data.size()*sizeof(Section);
}




int DecodeChannel::getSectionCount() const
{
    return m_data.size();
}

void DecodeChannel::getSection(int idx, int64_t *start, int64_t *end, QString *text)  const
{
    const DecodeChannel::Section* sect = getSectionAt(idx);
    if(text)
        *text = m_decoder->dataToString(sect->customData);
    if(start)
        *start = sect->startIdx;
    if(end)
        *end = sect->startIdx + sect->duration-1;
}


const DecodeChannel::Section* DecodeChannel::getSectionAt(int idx) const
{
    assert(0 <= idx && idx < m_data.size());
    return (const Section*)m_data[idx];
}


void DecodeChannel::getSectionTime(int idx, MTime *start, MTime *end, QString *text)  const
{
    int64_t startIdx = 0, endIdx = 0;
    getSection(idx, &startIdx, &endIdx, text);
    if(start)
        *start = MTime(startIdx, m_sampleRate);
    if(end)
        *end= MTime(endIdx, m_sampleRate);

}


/**
 * @brief Finds a section closest to a specific time.
 */
int DecodeChannel::findSectionByTime(MTime t)
{
    int tIdx = t.multiplyToInt(m_sampleRate);
    if(m_data.isEmpty())
        return -1;
    int startIdx = 0;
    int endIdx = m_data.size()-1;

    while(startIdx < (endIdx-1))
    {
        int midIdx = (endIdx+startIdx)/2;

        int64_t midT = getSectionAt(midIdx)->startIdx;
        if(midT < tIdx)
        {
            startIdx = midIdx;
        }
        else
        {
            endIdx = midIdx;
        }
    }
    assert((endIdx-startIdx) <= 1);
    int64_t sec1Time = getSectionAt(startIdx)->startIdx + getSectionAt(startIdx)->duration;
    int64_t sec2Time = getSectionAt(endIdx)->startIdx;
    if(llabs(sec1Time-tIdx) < llabs(sec2Time-tIdx))
        return startIdx;
    return endIdx;
}



//--------------------------------------------------------------------------
//
//
//
//--------------------------------------------------------------------------

/**
 * @brief Removes the first samples
 * @param count     Number samples to remove.
 */
void AnalogChannel::Page::removeFirst(int count)
{
    if(count <= 0)
        return;
    float *outPtr = &m_samples[0];
    float *inPtr = &m_samples[count];
    for(int i = count;i < m_sampleCount;i++)
    {
        *outPtr++ = *inPtr++;
    }
    m_sampleCount -= count;
    m_origoIdx += count;
    recalc();
}



/**
 * @brief Removes the first samples
 * @param count     Number samples to remove.
 */
void AnalogChannel::Page::removeLast(int count)
{
    if(count <= 0)
        return;
    m_sampleCount -= count;
    recalc();
}



void AnalogChannel::Page::append(const float *values, int count)
{
    assert(count > 0);

    float v = values[0];
    m_samples[m_sampleCount++] = v;

    float maxV = v;
    float minV = v;

    if(m_sampleCount == 1)
    {
        m_minV = minV;
        m_maxV = maxV;
    }

    for(int i = 1;i < count;i++)
    {
        v = values[i];
        m_samples[m_sampleCount++] = v;

        if(v < minV)
            minV = v;
        if(maxV < v)
            maxV = v;
    }


    m_minV = std::min(minV, m_minV);
    m_maxV = std::max(maxV, m_maxV);



}

AnalogChannel::AnalogChannel(int64_t origoSampleIdx)
 : m_origoIdx(origoSampleIdx)
    ,m_sampleRate(1)
    ,m_maxV(0.0)
    ,m_minV(0.0)
    ,m_sampleCount(0)
{

}


AnalogChannel::~AnalogChannel()
{
    for(int i = 0;i < m_data.size();i++)
    {
        Page *page = m_data[i];
        delete page;
    }

}



/**
 * @brief Looks for a page that contains a specific sample.
 * @param sampleIdx     The index of the sample.
 * @return The found page
 */
AnalogChannel::Page *AnalogChannel::findPage(int64_t sampleIdx, int *pageIdx)
{
    int minPageIdx = 0;
    int maxPageIdx = m_data.size()-1;
    int dbgCout = 0;

    assert(0 <= sampleIdx && sampleIdx < m_sampleCount);

    if(pageIdx)
        *pageIdx = 0;

    while(minPageIdx <= maxPageIdx)
    {
        int pivot = (maxPageIdx + minPageIdx) / 2;
        assert(0 <= pivot);
        assert(pivot < m_data.size());
        dbgCout++;
        assert(dbgCout < 20);

        Page *page = m_data[pivot];
        if(sampleIdx < page->m_origoIdx)
        {
            maxPageIdx = pivot-1;
            if(maxPageIdx < 0)
                return nullptr;
        }
        else if(page->m_origoIdx+page->m_sampleCount <= sampleIdx)
        {
            minPageIdx = pivot+1;
            if(maxPageIdx < minPageIdx)
                return nullptr;
        }
        else if(page->m_origoIdx <= sampleIdx && sampleIdx < page->m_origoIdx+page->m_sampleCount)
        {
            if(pageIdx)
                *pageIdx = pivot;
            return page;
        }
        else
            assert(0);
    }
    return nullptr;
}



AnalogChannel::Page *AnalogChannel::appendPage()
{
    Page *page = new Page;
    Page *lastPage = m_data.isEmpty() ? nullptr : m_data.getLast();
    if(lastPage)
        page->m_origoIdx = lastPage->m_origoIdx + lastPage->m_sampleCount;
    else
        page->m_origoIdx = 0;
    m_data.append(page);
    return page;
}

float AnalogChannel::getSampleAtTime(MTime t)
{
    int64_t sampleIdx = getSampleIndexAtTime(t);
    if(m_origoIdx <= sampleIdx && sampleIdx < m_origoIdx+getSampleCount())
        return getSample(sampleIdx);
    return 0.0;
}


MTime AnalogChannel::getSampleT(int64_t sampleIdx) const
{
    return getOrigoT() + MTime(sampleIdx,m_sampleRate);
}



float AnalogChannel::getSample(int64_t sampleIdx)
{
    Page *page = findPage(sampleIdx);
    if(page)
    {
        int pageIdx = sampleIdx - page->m_origoIdx;
        assert(0 <= pageIdx && pageIdx < page->m_sampleCount);
        return page->m_samples[pageIdx];
    }
    return 0.0;
}




void AnalogChannel::getSample(int64_t firstIdx, int64_t lastIdx, float *minValue, float *maxValue)
{
    float minV, maxV;
    int pageIdx = 0;

    assert(firstIdx <= lastIdx);
    assert(lastIdx < m_sampleCount);

    Page *page = findPage(firstIdx, &pageIdx);
    if(!page)
    {
        minV = maxV = 0.0;
    }
    else
    {

        int64_t subIdx = firstIdx - page->m_origoIdx;
        maxV = minV = page->m_samples[subIdx++];
        //assert(maxV == getSample(firstIdx));
        if(firstIdx != lastIdx)
        {
            for(int64_t i = firstIdx+1;i <= lastIdx;i++)
            {
                if(subIdx >= page->m_sampleCount)
                {
                    page = m_data[++pageIdx];

                    while((lastIdx-i+1) >= PAGE_SAMPLE_COUNT)
                    {
                        minV = std::min(page->m_minV, minV);
                        maxV = std::max(page->m_maxV, maxV);
                        i += PAGE_SAMPLE_COUNT;
                        page = m_data[++pageIdx];
                    }
                    subIdx = 0;

                }

                float v = page->m_samples[subIdx++];
                //assert(v == getSample(i));
                if(v < minV)
                    minV = v;
                if(maxV < v)
                    maxV = v;

            }
        }
    }
    *minValue = minV;
    *maxValue = maxV;

}


size_t AnalogChannel::getTotalMemory() const
{
    size_t totMem = m_data.getTotalMemory() + (m_sampleCount*sizeof(Page::m_samples[0]));
    return totMem;
}

MTime AnalogChannel::getTotalDuration() const
{
    return MTime(m_sampleCount,m_sampleRate);

}


void AnalogChannel::append(float v)
{
    append(&v,1);
}



void AnalogChannel::append(const float *v, int count)
{
    assert(0 < count);

    if(m_data.isEmpty())
        m_maxV = m_minV = *v;

    while(count > 0)
    {
        Page *page = nullptr;
        if(m_data.isEmpty())
            page = appendPage();
        else
        {
            page = m_data.getLast();
            if(page->m_sampleCount >= PAGE_SAMPLE_COUNT)
                page = appendPage();
        }

        int thisCount = std::min(count, PAGE_SAMPLE_COUNT-page->m_sampleCount);
        page->append(v, thisCount);

        m_sampleCount += thisCount;

        count -= thisCount;
        v += thisCount;

        if(page->m_maxV > m_maxV)
            m_maxV = page->m_maxV;
        if(page->m_minV < m_minV)
            m_minV = page->m_minV ;
    }

    verify(false);

    emit onNewData();
}



void AnalogChannel::verify(bool fullVerify) const
{
#ifdef NDEBUG
    Q_UNUSED(fullVerify);
#endif
#ifndef NEVER
#ifndef NDEBUG
    if(fullVerify)
    {
        size_t totSampleCount = 0;
        for(int i = 0;i < m_data.size();i++)
        {
            Page *page = m_data[i];
            assert(page->m_sampleCount > 0);
            assert(page->m_sampleCount <= PAGE_SAMPLE_COUNT);
            assert((size_t)page->m_origoIdx == totSampleCount);
            totSampleCount += page->m_sampleCount;
        }
        assert(totSampleCount == (size_t)m_sampleCount);
    }
#endif
#endif
    assert(m_sampleCount <= m_data.size()*PAGE_SAMPLE_COUNT);
    assert(m_sampleCount >= 0);
    assert(m_sampleRate > 0);
    assert(m_maxV >= m_minV);
}


void AnalogChannel::clear()
{
    for(int i = 0;i < m_data.size();i++)
    {
        Page *page = m_data[i];

        delete page;
    }
    m_data.clear();
    m_sampleCount = 0;
    m_maxV = m_minV = 0.0;
}



void AnalogChannel::Page::recalc()
{
    float v = m_samples[0];
    m_maxV = m_minV = v;
    for(int i = 1;i < m_sampleCount;i++)
    {
        v = m_samples[i];
        if(v > m_maxV)
            m_maxV = v;
        else if(v < m_minV)
            m_minV = v;
    }
}



void AnalogChannel::trimLeft(MTime firstT)
{
    int64_t samplesToRemove = getSampleIndexAtTime(firstT);
    if(samplesToRemove < 0)
        return;
    if(samplesToRemove > m_sampleCount)
        samplesToRemove = m_sampleCount;
    m_origoIdx += samplesToRemove;
    int pageCount = 0;
    while(samplesToRemove > 0)
    {
        Page *page = m_data[pageCount];
        if(page->m_sampleCount <= samplesToRemove)
        {
            samplesToRemove -= page->m_sampleCount;
            pageCount++;
            delete page;
        }
        else
        {
            page->removeFirst(samplesToRemove);
            samplesToRemove = 0;
        }
    }
    m_data.removeFirst(pageCount);

    // Update pages
    m_sampleCount = 0;
    for(int i = 0;i < m_data.size();i++)
    {
        Page *page = m_data[i];
        page->m_origoIdx = m_sampleCount;
        m_sampleCount += page->m_sampleCount;
    }

    verify();
}



int64_t AnalogChannel::getSampleIndexAtTime(MTime t)
{
    int64_t sampleIdx = t.multiplyToInt(getSampleRate()) - m_origoIdx;
    return sampleIdx;
}

void AnalogChannel::trimRight(MTime lastT)
{
    int64_t samplesToRemove = m_sampleCount - (getSampleIndexAtTime(lastT) + 1);
    if(samplesToRemove > m_sampleCount)
        samplesToRemove = m_sampleCount;
    if(samplesToRemove <= 0)
        return;

    m_sampleCount -= samplesToRemove;

    int pageCount = 0;
    while(samplesToRemove > 0)
    {
        Page *page = m_data.getAt(m_data.size()-1-pageCount);
        if(page->m_sampleCount <= samplesToRemove)
        {
            samplesToRemove -= page->m_sampleCount;
            pageCount++;
            delete page;
        }
        else
        {
            page->removeLast(samplesToRemove);
            samplesToRemove = 0;
        }
    }
    m_data.removeLast(pageCount);


    verify();
}

