#ifndef FILE_DECODERSPI_H
#define FILE_DECODERSPI_H

#include <QObject>
#include <QVariant>
#include <QStringList>

#include "stream.h"
#include "session.h"

#include "../decoder.h"



class DecoderSpi :  public Decoder
{
public:
    DecoderSpi(QObject *parent = nullptr);

    QString getName() const { return "SPI"; }

    void dispatchData();

    QString getTriggerTooltip();

    int getBlockDataSize() const { return 2; }
    QString dataToString(const void *dataPtr);
    virtual void *getEmptyData() { return nullptr; }

    void clearTriggerConfig() {}
    void setTriggerConfig(QString trigger) { Q_UNUSED(trigger); }


    static Decoder *createSpiDecoder();

    int getOutputChannelCount() { return 2; }
    QString getOutputName(int outIdx);


private:
    int m_confCpol;
    int m_confCpha;
    int m_confCsPolarity;
    int m_confWordSize;
    int m_confBitOrder;



};
#endif // FILE_DECODERSPI_H
