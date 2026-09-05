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

#ifndef FILE_RLE_H
#define FILE_RLE_H

#include <QVector>


#include "buffer.h"

void algo1_fromRle(const QVector<uint8_t> &inBuffer, RleBinBuffer *outBuffer);

void algo1_toRle(RleBinBuffer &inBuffer, QVector<uint8_t> *outBuffer);

void algo2_fromRle(QVector<uint8_t> inBuffer, QVector<char> *outBuffer);

void algo2_toRle(QVector<char> inBuffer, QVector<uint8_t> *outBuffer);


#endif // FILE_RLE_H

