#ifndef SESSION_H
#define SESSION_H

#include <QObject>
#include <mtreefile/mqtreefile.h>

#include "config.h"
#include "blockvector.h"
#include "buffer.h"
#include "stream.h"
#include "hugerlebinbuffer.h"
#include "mtime.h"






#include "channel.h"

class Session : public QObject
{
    Q_OBJECT
public:
    explicit Session(QObject *parent = nullptr);
    virtual ~Session();


public:

    void save(mtreefile::MQTreeFile *file);
    int load(mtreefile::MQTreeFile *file);

    GenericChannel *getGenericChannel(int channelIdx);
    DigitalChannel *getDigitalChannel(int channelIdx);
    DecodeChannel *getDecodedChannel(int channelIdx);
    AnalogChannel *getAnalogChannel(int channelIdx);

    GenericChannel *getChannelByName(QString name);
    DigitalChannel *getDigitalChannelByName(QString name);
    AnalogChannel *getAnalogChannelByName(QString name);


    void removeAllChannels();
    void removeChannel(int idx);

    void clearData();

    bool isDigitalChannel(int channelIdx) const;
    bool isAnalogChannel(int channelIdx) const;

    int findValueChange(int channelIdx, int64_t startSampleIdx, bool searchForward);



    int64_t getSampleCount(int channelIdx) const;
    int64_t getSampleCount() const;

    // Get duration of session in seconds
    MTime getTotalDuration() const;
    MTime getFirstSampleT() const;
    MTime getLastSampleT() const;

    void trimLeft(MTime firstTime);
    void trimRight(MTime lastTime);

    size_t getTotalMemory() const;

    bool hasSamples() { return getSampleCount() == 0 ? false : true; }


    int getChannelCount() const;
    QString getChannelName(int channelIdx);
    QString getChannelLabel(int channelIdx);
    void setChannelLabel(int channelIdx, QString label);
    int64_t getSampleRate() const;
    int64_t getSampleRate(int channelIdx) const;
    int64_t getBandwidth() const;



    int getChannelHeight(int channelIdx) { return m_channels[channelIdx]->getChannelHeight(); }
    void setChannelHeight(int channelIdx, int height) { m_channels[channelIdx]->setChannelHeight(height); }


    void appendSample(int channelIdx, bool v);
    void appendSample(DigitalChannel *ch, bool v);

    QVector<DecodeChannel *> getDecodeChannels();
    QVector<AnalogChannel *> getAnalogChannels();
    QVector<DigitalChannel *> getDigitalChannels();
    void removeDecodedChannels();


    AnalogChannel *addAnalogChannel(QString name, int64_t origoSampleIdx);
    DigitalChannel *addDigitalChannel(QString name, int64_t origoSampleIdx);

    DecodeChannel *addDecodeChannel(QString name, Decoder *decoder);

    bool isStreaming() const { return m_streaming; }
    void setStreaming(bool streaming) { m_streaming = streaming; }
signals:
    void dataChanged();

private:

    QVector<GenericChannel*> m_channels;
    bool m_streaming;
};




#endif // SESSION_H
