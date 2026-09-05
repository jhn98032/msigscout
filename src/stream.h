#ifndef STREAM_H
#define STREAM_H

#include <QObject>
#include <QVector>
#include <QHash>
#include <QMutex>
#include <QQueue>

#include "buffer.h"
#include "mtime.h"



class StreamUnit : public QObject
{
    Q_OBJECT
public:
    explicit StreamUnit(QObject *parent = nullptr);

    void addInput(BinBuffer *buffer);
    void sendOutput(const BinBuffer &buffer);

    void setInputSampleRate(int64_t sampleRate);
    int64_t getSampleRate() const;


    BinBuffer *getInput();

    void addDest(StreamUnit *dest);
    void removeDest(StreamUnit *dest);
    void clearAllDest();

    int64_t getOrigoIdx() const;
    void setOrigoIdx(int64_t origoIdx);

signals:

    void onDataInput();

private:
    QQueue<BinBuffer *> m_inBuffers;
    QVector<StreamUnit *> m_dests;
    QMutex m_mutex;
    int64_t m_inputSampleRate;
    int64_t m_origoIdx;
};







#endif // STREAM_H
