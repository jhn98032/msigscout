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
        DigitalChannel *m_diCh;


        int64_t getSampleRate() const { return m_diCh->getSampleRate();}

    };
    struct OutputChannel
    {
        QString m_label; // Label of decoded channel (Eg: "MISO")
        DecodeChannel *deCh;
    };

public:
    explicit Decoder(QObject *parent = nullptr);

    virtual ~Decoder();


    virtual void start() = 0;
    virtual void dispatchData() = 0;

    virtual int getBlockDataSize() const = 0;
    virtual QString dataToString(const void *dataPtr) = 0;
 //  virtual void *getEmptyData() = 0 ;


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
    void setInputChannel(int inIdx, DigitalChannel *diCh);

    void setInputSampleRate(int inIdx, int64_t sampleRate);

    DigitalChannel *getInputChannel(int inIdx);

    void setDecodeChannel(int outIdx, DecodeChannel *deCh);
    DecodeChannel *getDecodeChannel(int outIdx);
    int getOutputChannelCount() { return m_outputs.size(); }
    Decoder::OutputChannel *addOutputChannel(QString name);
    QString getOutputName(int outIdx);


    int64_t getFirstValidIdx();
    int64_t getLastValidIdx();



    SettingsStore *getSettings() { return &m_conf; }

protected:
    InputChannel* addInputChannel(QString label);

signals:
    void onTriggered();

public slots:
    void onData();

protected:
    QVector<OutputChannel *> m_outputs;
    SettingsStore m_conf;
    QVector<InputChannel*> m_inputs;
    QString m_label; //!< Name of the bus (Eg: "Debugserial #2")
    int64_t m_buffPos; // Current sample index in the current input sample
};



#endif // DECODER_H
