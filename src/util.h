/*
 * Copyright (C) 2014-2018 Johan Henriksson.
 * All rights reserved.
 *
 * This software may be modified and distributed under the terms
 * of the BSD license.  See the LICENSE file for details.
 */

#ifndef FILE__UTIL_H
#define FILE__UTIL_H

#include <QString>
#include <QPointF>
#include <unistd.h>




QString deltaTimeToString(double deltaSec);
QString deltaTimeToString(double deltaSec, int precision);
double stringToDeltaTime(QString t);


QString freqToString(double freq);

QString sampleRateToText(uint64_t rate);
QString bandwidthToText(uint64_t rate);





QString sampleTimeToString(double timeT);

QString memorySizeToString(size_t memsize);
size_t stringToMemorySize(QString str);


QString intToString(size_t i);

QString insertDividersInString(QString text);

uint8_t bitReverseU8(uint8_t d);
uint32_t bitReverseU32(uint32_t d);

#endif // FILE__UTIL_H

