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

#ifndef DECODERFACTORY_H
#define DECODERFACTORY_H

#include <QObject>
#include <QVector>


#include "decoder.h"


class DecoderFactory : public QObject
{
    Q_OBJECT
private:
    explicit DecoderFactory(QObject *parent = nullptr);


public:
    typedef Decoder *(*CreateDecoderFunc)();

    struct DecoderInfo
    {
        CreateDecoderFunc func;
        QString name;
    } ;


    Decoder *createDecoder(QString name);

    void registerDecoder(QString name, CreateDecoderFunc createFunc);
    QStringList getDecoderNames();

    static DecoderFactory *getFactory();

private:
    QVector<DecoderInfo> m_decoders;

};



#endif // DECODERFACTORY_H
