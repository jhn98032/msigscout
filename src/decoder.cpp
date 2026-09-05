//#define ENABLE_DEBUGMSG

#include "decoder.h"

#include "log.h"
#include "qtutil.h"


Decoder::Decoder(QObject *parent)
    : QObject(parent)
{
    m_inputSampleOrigo = 0;

    for(int i = 0;i < 4;i++)
        m_outChannels[i] = nullptr;

    m_conf.addString(&m_label, "", "", "Name", true, "Name of bus");

}




/**
 * @brief Called once to prepare the decoder for data before the first datablock.
 */
void Decoder::start()
{


}





void Decoder::setInputSampleRate(int inIdx, int64_t sampleRate)
{
    for(DecodeChannel *ch :m_outChannels)
    {
        if(ch)
            ch->setSampleRate(sampleRate);
    }
    m_inputStreams[inIdx].setInputSampleRate(sampleRate);
}


int Decoder::getInputChannelCount() const
{
    return m_inputChannelLabel.size();
}

void Decoder::setInputChannelValue(int inIdx, QString name)
{
    m_inputChannelValue[inIdx] = name;
}


QString Decoder::getInputChannelValue(int inIdx) const
{
    return m_inputChannelValue[inIdx];
}
QString Decoder::getInputChannelLabel(int inIdx) const
{
    return m_inputChannelLabel[inIdx];
}


void Decoder::addInputChannel(QString name)
{
    m_inputChannelLabel += name;
    m_inputChannelValue += "";
}


void Decoder::setOrigoIdx(int inIdx, int64_t origoIdx)
{
    m_inputStreams[inIdx].setOrigoIdx(origoIdx);
}
void Decoder::addInput(int inIdx, BinBuffer *buffer)
{
    m_inputStreams[inIdx].addInput(buffer);
}

StreamUnit *Decoder::getInputStream(int inIdx)
{
    return &m_inputStreams[inIdx];
}

void Decoder::setDecodeChannel(int outIdx, DecodeChannel *deCh)
{
    m_outChannels[outIdx] = deCh;
}


