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
