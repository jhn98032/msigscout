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

#include "rle.h"

#include "log.h"



/**
 @brief Encodes to 'RunLengthEncoded' data.
 @param inBuffer      Indata
 @param outBuffer     Outdata

 RLE starts with 0. A byte encodes how many 0s there is.
 Then follows a byte that tells how many 1s there is.
 This is then repeated.

 More that 0xfe count is encoded with 0xff, <upper 8 bits of count>, <lower 8 bits of count>.
*/
void algo1_toRle(RleBinBuffer &inBuffer, QVector<uint8_t> *outBuffer)
{
    char currentC = 0;
    int cnt = 0;
    int rawBufferSize;
    const uint8_t *rawBuff = inBuffer.getBuffer(&rawBufferSize);
    for(int i = 0;i < rawBufferSize;i++)
    {
        char c = (i%2 == 0) ? 0 : 1;
        uint8_t inCnt = rawBuff[i];
        if(inCnt == 0)
            continue;
        if(c == currentC)
        {
            cnt+=inCnt;
            if(cnt >= 0xffff)
            {
                outBuffer->append(0xff);     // 0xff = Extended RLE code marker
                outBuffer->append(0xff);     // High 8 RLE bits
                outBuffer->append(0xff);     // Low 8 RLE bits

                outBuffer->append(0x0);     // Add a RLE=0 entry to continue with this level.
                cnt -= 0xffff;
            }
        }
        else
        {
            assert(cnt <= 0xffff);
            if(cnt > 0xfe)
            {
                outBuffer->append(0xff);     // 0xff = Extended RLE code marker
                outBuffer->append((cnt>>8)&0xff);    // High 8 RLE bits
            }
            outBuffer->append(cnt&0xff);             // Low 8 RLE bits
            currentC = c;
            cnt = inCnt;
        }
    }
    // Last input byte?
    if(cnt > 0)
    {
        if(cnt > 0xfe)
        {
            outBuffer->append(0xff);             // 0xff = Extended RLE code marker
            outBuffer->append((cnt>>8)&0xff);    // High 8 RLE bits
        }
        outBuffer->append(cnt&0xff);             // Low 8 RLE bits
    }

#ifdef NEVER
    QVector<char> tmpOut;
    algo1_fromRle(*outBuffer, &tmpOut);
    assert(tmpOut.size() == inBuffer.size());
    assert(memcmp(tmpOut.data(), inBuffer.data(), inBuffer.size()) == 0);
#endif
}



/**
 @brief Decodes from 'RunLengthEncoded' data.
 @param inBuffer      Indata
 @param outBuffer     Outdata

 @see algo1_toRle()
*/
void algo1_fromRle(const QVector<uint8_t> &inBuffer, RleBinBuffer *outBuffer)
{
    char currentC = 0;
    for(int i = 0;i < inBuffer.size();i++)
    {
        uint8_t c = inBuffer[i];
        int cnt;
        if(c == 0xff)
        {
            cnt = ((unsigned int)inBuffer[i+1])<<8;
            cnt |= ((unsigned int)inBuffer[i+2]);
            i+=2;
        }
        else
            cnt = c;

        outBuffer->append(currentC, cnt);
        currentC = currentC ? 0 : 1;

    }


}




/**
 @brief Encodes to 'RunLengthEncoded' data.
 @param inBuffer      Indata
 @param outBuffer     Outdata

 RLE starts with 0. A nibble encodes how many 0s there is.
 Then follows a nibble that tells how many 1s there is.
 This is then repeated.
*/
void algo2_toRle(QVector<char> inBuffer, QVector<uint8_t> *outBuffer)
{
    char currentC = 0;
    int cnt = 0;
    uint8_t outByte = 0;
    for(int i = 0;i < inBuffer.size();i++)
    {
        char c = inBuffer[i] ? 1 : 0;
        if(c == currentC)
        {
            cnt++;
            if(cnt == 0xf)
            {
                if(currentC == 0)
                    outByte = 0xf0;
                else
                {
                    outByte |= 0x0f;
                    outBuffer->append(outByte);
                }
                currentC = currentC ? 0 : 1;
                cnt = 0;
            }
        }
        else
        {
            assert(cnt <= 0xf);
            if(currentC == 0)
                outByte = cnt<<4;
            else
            {
                outByte |= cnt;
                outBuffer->append(outByte);
            }
            currentC = c;
            cnt = 1;
        }
    }
    // Last input byte?
    if(currentC == 0)
        outByte = cnt<<4;
    else
    {
        outByte |= cnt;
    }
    outBuffer->append(outByte);

#ifdef NEVER
    QVector<char> tmpOut;
    algo2_fromRle(*outBuffer, &tmpOut);
    assert(tmpOut.size() == inBuffer.size());
    assert(memcmp(tmpOut.data(), inBuffer.data(), inBuffer.size()) == 0);
#endif
}



/**
 @brief Decodes from 'RunLengthEncoded' data.
 @param inBuffer      Indata
 @param outBuffer     Outdata

 @see algo2_toRle()
*/
void algo2_fromRle(QVector<uint8_t> inBuffer, QVector<char> *outBuffer)
{
    for(int i = 0;i < inBuffer.size();i++)
    {
        uint8_t c = inBuffer[i];
        outBuffer->insert(outBuffer->size(), c>>4, 0);
        outBuffer->insert(outBuffer->size(), c&0x0f, 1);

    }


}


