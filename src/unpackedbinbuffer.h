#ifndef UNPACKEDBINBUFFER_H
#define UNPACKEDBINBUFFER_H

#include <QVector>

#include "buffer.h"


/**
 * @brief Holds binary values (one pixel per byte)
 */
class UnpackedBinBuffer
{
public:
    UnpackedBinBuffer();
    UnpackedBinBuffer(const UnpackedBinBuffer &src);
    virtual ~UnpackedBinBuffer();

    void append(const UnpackedBinBuffer &src);
    void append(bool c);
    void append(bool c, int count);
    size_t getSampleCount() const;
    size_t getBytesUsed() const;


    void clear();
    bool operator [] (int index) const;
    bool getAt(int index) const;


    SigState getSample(size_t firstIdx, size_t lastIdx) const;

    void trimLeft(int count);
    void trimRight(int count);


    bool isEmpty() const;


private:
    void ensureSize(int s);

private:
    bool *m_data;
    int m_count; //!< Number of bytes used in m_data
    int m_maxSize;  //!< Size in bytes of m_data


};




#endif // UNPACKEDBINBUFFER_H
