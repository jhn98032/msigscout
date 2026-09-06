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

#ifndef DECODER_H
#define DECODER_H

#include <QObject>
#include <QVariant>
#include <QStringList>

#include "stream.h"
#include "session.h"
#include "settingsstore.h"




class Decoder : public QObject
{
    Q_OBJECT
public:
    struct InputChannel
    {
        QString m_label; // Label of decoded channel (Eg: "MISO")
        QString m_value; // Name of digital channel (Eg: "D1")
        StreamUnit m_inputStreams;


        int64_t getSampleRate() const { return m_inputStreams.getSampleRate();}
        int64_t getOrigoIdx() const { return m_inputStreams.getOrigoIdx();}
        BinBuffer *getInput() { return m_inputStreams.getInput(); }

    };
    struct OutputChannel
    {
        QString m_label; // Label of decoded channel (Eg: "MISO")
        DecodeChannel *deCh;
    };

public:
    explicit Decoder(QObject *parent = nullptr);

    virtual ~Decoder();


    virtual void start();
    virtual void dispatchData() = 0;

    virtual int getBlockDataSize() const = 0;
    virtual QString dataToString(const void *dataPtr) = 0;
    virtual void *getEmptyData() = 0 ;


    virtual QString getName() const = 0;

    QString getLabel() const { return m_label; }


    /**
     * @brief Returns user help text for writing trigger string.
     */
    virtual QString getTriggerTooltip() = 0;
    /**
     * @brief Removes the trigger
     */
    virtual void clearTriggerConfig() = 0;
    /**
     * @brief Sets the trigger to use for the decoder
     */
    virtual void setTriggerConfig(QString trigger) = 0;


    int getInputChannelCount() const;
    QString getInputChannelLabel(int inIdx) const;
    QString getInputChannelValue(int inIdx) const;
    void setInputChannelValue(int inIdx, QString name);

    void setOrigoIdx(int inIdx, int64_t origoIdx);
    void setInputSampleRate(int inIdx, int64_t sampleRate);
    void addInput(int inIdx, BinBuffer *buffer);

    StreamUnit *getInputStream(int inIdx);

    void setDecodeChannel(int outIdx, DecodeChannel *deCh);
    int getOutputChannelCount() { return m_outputs.size(); }
    Decoder::OutputChannel *addOutputChannel(QString name);
    QString getOutputName(int outIdx);



    SettingsStore *getSettings() { return &m_conf; }

protected:
    InputChannel* addInputChannel(QString label);

signals:
    void onTriggered();

public slots:
    void onData();

protected:
    QVector<OutputChannel *> m_outputs;
    size_t m_inputSampleOrigo;  // The sample index of the first input sample received
    SettingsStore m_conf;
    QVector<InputChannel*> m_inputs;
    QString m_label; //!< Name of the bus (Eg: "Debugserial #2")
};



#endif // DECODER_H
