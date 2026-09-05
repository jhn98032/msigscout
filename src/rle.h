#ifndef FILE_RLE_H
#define FILE_RLE_H

#include <QVector>


#include "buffer.h"

void algo1_fromRle(const QVector<uint8_t> &inBuffer, RleBinBuffer *outBuffer);

void algo1_toRle(RleBinBuffer &inBuffer, QVector<uint8_t> *outBuffer);

void algo2_fromRle(QVector<uint8_t> inBuffer, QVector<char> *outBuffer);

void algo2_toRle(QVector<char> inBuffer, QVector<uint8_t> *outBuffer);


#endif // FILE_RLE_H

