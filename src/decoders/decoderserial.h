#ifndef FILE_DECODERSERIAL_H
#define FILE_DECODERSERIAL_H

#include <QObject>
#include <QVariant>
#include <QStringList>

#include "stream.h"
#include "session.h"

#include "../decoder.h"


class DecoderSerial :  public Decoder
{
public:
    DecoderSerial(QObject *parent = nullptr);

    struct  __attribute__((packed))  CustomData
    {
        bool m_isData;
        char m_byte;
#ifndef NDEBUG
        char magic;
#endif
    };

    int getBlockDataSize() const { return sizeof(CustomData); }
    QString dataToString(const void *dataPtr);

    static Decoder *createSerialDecoder();

    void dispatchData();

    void *getEmptyData();

    int getOutputChannelCount() { return 1; }
    QString getOutputName(int outIdx) { Q_UNUSED(outIdx); return "serial"; }

    QString getTriggerTooltip();

    virtual void start();

    void clearTriggerConfig();
    void setTriggerConfig(QString trigger);

    QString getName() const { return "Serial"; }

private:
    void checkTrigger(uint8_t byte);

public slots:
    void onData();

public:

    int64_t m_lastBitSamplePos; //!< The sampling position of the last byte
    int64_t m_startPos;     //!< The position where the next byte sampling should be done at
    int64_t m_byteStartSampleIdx;
    int m_lastBitIdx;

    int m_baudrate;
    int m_parity;
    int m_inputChannelIdx;

    QVector<char> m_triggerList;
    QVector<char> m_charQueue;

};


#endif // FILE_DECODERSERIAL_H
