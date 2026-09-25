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

#ifndef CHANNEL_H
#define CHANNEL_H


#include <QObject>
#include <QColor>

#include "config.h"
#include "blockvector.h"
#include "hugerlebinbuffer.h"
#include "circularbuffer.h"
#include "mtime.h"


class DecodeChannel;
class DigitalChannel;
class AnalogChannel;
class Decoder;



class GenericChannel : public QObject
{
    Q_OBJECT
public:
    GenericChannel();
    virtual ~GenericChannel() {}

    int getChannelHeight() const;
    void setChannelHeight(int height);
    virtual int getMinChannelHeight() const = 0;

    virtual int64_t getSampleCount() const = 0;

    virtual size_t getTotalMemory()  const = 0;
    virtual MTime getTotalDuration() const = 0;
    virtual MTime getFirstSampleT() const = 0;


    virtual void clear() = 0;

    virtual void trimLeft(MTime firstT) = 0;
    virtual void trimRight(MTime lastT) = 0;

    virtual DecodeChannel *getDecodeChannel() { return nullptr; }
    virtual DigitalChannel *getDigitalChannel() { return nullptr; }
    virtual AnalogChannel *getAnalogChannel() { return nullptr; }

    virtual const DecodeChannel *getDecodeChannel() const { return nullptr; }
    virtual const DigitalChannel *getDigitalChannel() const { return nullptr; }
    virtual const AnalogChannel *getAnalogChannel() const { return nullptr; }

    void setChannelName(QString name) { m_name = name; }
    QString getChannelName() const { return m_name; }
    QString getChannelLabel() const { return m_label; }
    void setChannelLabel(QString label) { m_label = label; }

signals:
    void onNewData();

private:
    int m_channelHeight;
    QString m_name;     // The name of the channel (Eg: "D0")
    QString m_label;    // The label of the channel (Eg: "Clock 2")
};


struct DecodeChannel : public GenericChannel
{
public:
    Q_OBJECT
private:
    struct Section
    {
        int64_t startIdx;
        int64_t duration;
        char customData[MAX_DECODER_DATALEN];
    };

public:

    DecodeChannel(Decoder *decoder);

    int getMinChannelHeight() const { return MINIMUM_DECODER_CHANNEL_HEIGHT; }

    size_t getTotalMemory() const;
    MTime getTotalDuration() const;

    void trimLeft(MTime firstT);
    void trimRight(MTime lastT);

    MTime getFirstSampleT() const;

    int getSampleRate() const  { return m_sampleRate; }
    void setSampleRate(int sampleRate)  { m_sampleRate = sampleRate; }

    int64_t getSampleCount() const;


    void clear();

    DecodeChannel *getDecodeChannel() { return this; }
    const DecodeChannel *getDecodeChannel() const { return this; }

    int getSectionCount() const;
    void getSection(int idx, int64_t *start, int64_t *end, QString *text = nullptr) const;
    void getSectionTime(int idx, MTime *start, MTime *end, QString *text = nullptr) const;
    void addSection(int64_t startIdx, int durationSamples, void *data, int dataLen);
    bool isEmpty() const { return m_data.isEmpty(); }

    int findSectionByTime(MTime t);


private:
    const Section* getSectionAt(int idx) const;


private:
    Decoder *m_decoder;
    BlockVector m_data;
    int m_sampleRate;

};

struct DigitalChannel : public GenericChannel
{
    Q_OBJECT
public:


private:
    HugeRleBinBuffer m_data;

public:
    struct Iterator
    {
        bool getSample(int64_t idx);
        bool isAtEnd();
    };
public:
    Iterator getIterator()  { return Iterator(); }

    DigitalChannel(int64_t origoSampleIdx);

    int getMinChannelHeight() const { return MINIMUM_DIGITAL_CHANNEL_HEIGHT; }

    DigitalChannel *getDigitalChannel() { return this; }
    const DigitalChannel *getDigitalChannel() const { return this; }

    void trimLeft(MTime firstT);
    void trimRight(MTime lastT);

    void clear();
    int64_t getSampleRate() const;
    void setSampleRate(int64_t sampleRate);


    size_t getTotalMemory() const;

    int64_t getFirstValidIdx() const { return m_origoIdx; }
    int64_t getLastValidIdx() const { return m_origoIdx+(getSampleCount()-1); }

    MTime getOrigoT() const { return MTime(m_origoIdx, m_sampleRate); }

    /**
    * @brief Returns the time of the first sample.
     */
    MTime getFirstSampleT() const { return MTime(m_origoIdx, m_sampleRate); }

    int64_t getSampleIndexAtTime(MTime t);

    bool getSampleAtTime(MTime t);
    MTime getSampleT(int64_t sampleIdx) const;

    bool getSample(int64_t idx);
    SigState getSample(int64_t firstIdx, int64_t lastIdx);

    int64_t findValueChange(int64_t startSampleIdx, bool searchForward);
    int64_t getSampleCount() const;


    // Get duration of session in seconds
    MTime getTotalDuration() const { return MTime(getSampleCount(), getSampleRate());}

    HugeRleBinBuffer &getBuffer_() { return m_data; }
    void append(const RleBinBuffer &src);
    void appendSample(bool v);


private:
    int64_t m_sampleRate;
    int64_t m_origoIdx; // The time of the first sample


};

class AnalogChannel : public GenericChannel
{
    Q_OBJECT
public:
    static const int PAGE_SAMPLE_COUNT = 1024;  // Max number of samples each page can contain

    struct Page
    {
        Page()
            : m_sampleCount(0)
            ,m_origoIdx(0)
        {}
        virtual ~Page()
        {
        }
        void removeFirst(int count);
        void removeLast(int count);
        void recalc();

        void append(const float *values, int count);

    public:
        float m_samples[PAGE_SAMPLE_COUNT];
        int m_sampleCount;
        int64_t m_origoIdx;   //!< The index of the first sample
        float m_maxV;
        float m_minV;
    };

public:
    AnalogChannel(int64_t origoSampleIdx);
    virtual ~AnalogChannel();

    void setUnit(QString unit) { m_unit = unit; }
    QString getUnit() { return m_unit; }

    int getMinChannelHeight() const { return MINIMUM_ANALOG_CHANNEL_HEIGHT; }

    float getSample(int64_t idx);
    void getSample(int64_t firstIdx, int64_t lastIdx, float *minValue, float *maxValue);
    float getSampleAtTime(MTime t);

    void setOrigoT(MTime origoT){ m_origoIdx = origoT.multiplyToInt(m_sampleRate); }

    int64_t getFirstValidIdx() const { return m_origoIdx; }
    int64_t getLastValidIdx() const { return m_origoIdx+(getSampleCount()-1); }


    MTime getOrigoT() const { return MTime(m_origoIdx, m_sampleRate); }
    MTime getFirstSampleT() const { return getSampleT(0); }
    MTime getSampleT(int64_t sampleIdx) const;

    size_t getTotalMemory() const;
    MTime getTotalDuration() const ;

    void clear();

    int64_t getSampleIndexAtTime(MTime t);


    void trimLeft(MTime firstT);
    void trimRight(MTime lastT);

    int64_t getSampleRate() const { return m_sampleRate; }
    void setSampleRate(int64_t sampleRate) { m_sampleRate = sampleRate; }
    int64_t getSampleCount() const { return m_sampleCount; }

    AnalogChannel *getAnalogChannel() { return this; }
    const AnalogChannel *getAnalogChannel() const { return this; }

    void append(float v);
    void append(const float *v, int count);

    float getMinY() { return m_minV; }
    float getMaxY() { return m_maxV; }

private:
    Page *findPage(int64_t sampleIdx, int *pageIdx = nullptr);
    Page *appendPage();
    void verify(bool fullVerify = true) const;

private:
    CircularBuffer <Page*>m_data;
    int64_t m_origoIdx; // The time of the first sample
    int64_t m_sampleRate;
    float m_maxV;
    float m_minV;
    int64_t m_sampleCount;
    QString m_unit;
};





#endif // CHANNEL_H
