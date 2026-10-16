/*
 * Copyright (C) 2014-2018 Johan Henriksson.
 * All rights reserved.
 *
 * This software may be modified and distributed under the terms
 * of the BSD license.  See the LICENSE file for details.
 */

#include "util.h"

#include <assert.h>
#include <QString>
#include <QFile>
#include <QProcess>
#include <QMap>

#include <math.h>
#include <inttypes.h>

#include "config.h"



/**
 * @brief Returns a string for a given sample time.
 * @param sampleT       The time in seconds since the start of sampling.
 * @return The string.
 */
QString sampleTimeToString(double sampleT)
{
    return QString::asprintf("%.3fs",  sampleT);
}



/**
 * @brief Converts a string to a memory size.
 * @param str   The string to convert (Eg: "100 MiB")
 * @return The size in bytes.
 */
size_t stringToMemorySize(QString str)
{
    size_t m = 1;
    str = str.trimmed();
    str = str.replace("~", "");
    str = str.replace(" ", "");
    if(str.isEmpty())
        return 0;
    int unitStrLen = 0;
    for(int i = str.length()-1;i >= 0;i--)
    {
        if(str[i].isLetter())
            unitStrLen++;
        else
            break;
    }
    QString unitText = str.right(unitStrLen);
    QString valueText = str.left(str.length()-unitStrLen);
    if(unitText == "MiB" || unitText == "M")
    {
        m = 1024*1024;
    }
    else if(unitText == "KiB" || unitText == "K")
    {
        m = 1024;
    }
    else if(unitText == "GiB" ||  unitText == "G")
    {
        m = 1024*1024*1024;
    }
    valueText = valueText.trimmed();
    double d = valueText.toDouble();
    d *= (double)m;
    return (size_t)d;
}



/**
 * @brief Creates a descriptive string for a memory size.
 * @param memsize       The size.
 * @return The string (Eg: "102 MiB").
 */
QString memorySizeToString(size_t memsize)
{
    if(memsize > 10*1024*1024LL || (memsize%(1024LL*1024LL)) == 0)
    {
        QString avgText = (memsize%(1024LL*1024LL) == 0) ? "" : "~";
        return avgText + QString::asprintf("%lld MiB", memsize/(1024LL*1024LL));
    }
    if(memsize > 10*1024LL || (memsize%1024LL) == 0)
    {
        QString avgText = (memsize%(1024LL) == 0) ? "" : "~";
        return avgText + QString::asprintf("%lld KiB", memsize/1024LL);
    }
    return QString::asprintf("%lld bytes", (long long)memsize);
}


QString freqToString(double freq)
{
    if(freq > 0.1e9)
        return QString::asprintf("%.3f GHz", freq/1.0e9);
    else if(freq > 0.1e6)
        return QString::asprintf("%.3f MHz", freq/1.0e6);
    else if(freq > 0.1e3)
        return QString::asprintf("%.3f kHz", freq/1.0e3);

    return QString::asprintf("%.3f Hz", freq);
}


double stringToDeltaTime(QString str)
{
    double m = 1.0;
    str = str.trimmed();
    str = str.replace("minutes", "m");
    str = str.replace("sec", "s");
    str = str.replace(" ", "");
    if(str.endsWith("ms"))
    {
        str = str.left(str.length()-2);
        m = 1.0e-3;
    }
    else if(str.endsWith("us"))
    {
        str = str.left(str.length()-2);
        m = 1.0e-6;
    }
    else if(str.endsWith("ns"))
    {
        str = str.left(str.length()-2);
        m = 1.0e-9;
    }
    else if(str.endsWith("h"))
    {
        str = str.left(str.length()-1);
        m = 60.0*60.0;
    }
    else if(str.endsWith("s"))
    {
        str = str.left(str.length()-1);
        m = 1.0;
    }
    double d = str.toDouble();
    d *= m;
    return d;
}

/**
 * @param deltaSec      The time to convert to a string.
 * @param precision     The number of digits to include after the decimal point for floating-point values
 * @return
 */
QString deltaTimeToString(double deltaSec, int precision)
{
    assert(precision >= 0);
    double absDelta = fabs(deltaSec);
    if(deltaSec == 0.0)
        return "0.0";
    if(absDelta > 100.0*1000.0)
        return QString::asprintf("%.*f minutes",  precision, (deltaSec/60.0));
    if(absDelta > 1.0)
        return QString::asprintf("%.*f sec" , precision, (deltaSec));
    if(absDelta > 1.0e-3)
    {
        return QString::asprintf("%.*f ms" , std::max(0,precision-3), (deltaSec*1000.0));
    }
    if(absDelta > 1.0e-6)
        return QString::asprintf("%.*f us" , std::max(0, precision-6), (deltaSec*1.0e6));
    if(absDelta > 1.0e-9)
        return QString::asprintf("%.*f ns", std::max(0, precision-9), (deltaSec*1.0e9));
    return QString::asprintf("%.3f ns",(deltaSec*1.0e9));
}

/**
 * @param deltaSec      The time to convert to a string.
 * @return
 */
QString deltaTimeToString(double deltaSec)
{
    double absDelta = fabs(deltaSec);
    if(deltaSec == 0.0)
        return "0.0";
    if(absDelta > 100.0*1000.0)
        return QString::asprintf("%g minutes",  (deltaSec/60.0));
    if(absDelta >= 1.0)
        return QString::asprintf("%g sec" ,  (deltaSec));
    if(absDelta >= 1.0e-3)
        return QString::asprintf("%g ms" , (deltaSec*1000.0));
    if(absDelta >= 1.0e-6)
        return QString::asprintf("%g us" ,  (deltaSec*1.0e6));
    if(absDelta >= 1.0e-9)
        return QString::asprintf("%g ns",(deltaSec*1.0e9));
    return QString::asprintf("%.3f ns",(deltaSec*1.0e9));
}





QString sampleRateToText(uint64_t rate)
{
    if(rate%1000000 == 0)
        return QString::asprintf("%" PRIu64 " Msps", (uint64_t)(rate/1000000LU));
    if(rate%1000 == 0)
        return QString::asprintf("%" PRIu64 " ksps", (uint64_t)(rate/1000LU));

    return QString::asprintf("%" PRIu64 " sps", (uint64_t)rate);
}


/**
 * @brief Creates a string describing a bandwidth.
 * @param rate      Bandwith in bytes per second.
 * @return A string (Eg: "10 MiB/sec")
 */
QString bandwidthToText(uint64_t rate)
{
    if(rate%(1024*1024L) == 0)
        return QString::asprintf("%" PRIu64 " MiB/sec", (uint64_t)(rate/(1024*1024LU)));
    if(rate%1024 == 0)
        return QString::asprintf("%" PRIu64 " KiB/sec", (uint64_t)(rate/1024LU));
    if(rate/1024L > 2000)
        return QString::asprintf("~%.1f MiB/sec", (double)(rate/(double)(1024*1024)));
    if(rate > 2000)
        return QString::asprintf("~%.1f KiB/sec", (double)rate/(double)(1024.0));

    return QString::asprintf("%" PRIu64 " Bytes/sec", (uint64_t)rate);
}




/**
 * @brief Insert small marks in a string describing float/int for each thousand,million, micro and so on.
 * @param text      To convert.
 * @return The result.
 *
 * Eg: insertDividersInString("1000") => "1'000".
 *     insertDividersInString("0,000010") => "0,000'010".
 *
 */
QString insertDividersInString(QString text)
{
#ifdef LARGE_NUMBER_DIVIDER
    if(text.isEmpty())
        return text;
    if(!text[0].isDigit())
        return text[0] + insertDividersInString(text.mid(1));

    QChar divChar = LARGE_NUMBER_DIVIDER;
    int pointPos = text.indexOf('.');
    if(pointPos == -1)
        pointPos = text.indexOf(',');
    if(pointPos != -1)
    {
        QString inText = text;
        text = "";
        for(int i = 0;i < inText.length();i++)
        {
            QChar c = inText[i];
            if(i < pointPos || pointPos+1 < i)
            {
                int num = -1;
                if(i < pointPos)
                    num = (pointPos-i)%3;
                else if(i > pointPos)
                    num = (i-pointPos-1)%3;

                if(num == 0 && i != 0)
                    text += divChar;
            }
            text += c;
        }

    }
#endif
    return text;
}


QString intToString(size_t i)
{
    QString s;
    const QString s1 = QString::number(i);
    for(int i = 0;i < s1.length();i++)
    {
        if((i-s1.length())%3 == 0 && i != 0)
            s += '\'';
        s += s1[i];
    }
    return s;
}



/**
 * @brief Reverses the bits in a uint8_t (MSB to LSB)
 * @param d   Data to reverse
 * @return  The reversed.
 *
 * Eg:   bitReverse(0b10000000) -> 0b00000001
 */
uint8_t bitReverseU8(uint8_t d)
{
    d = (d & 0xF0) >> 4 | (d & 0x0F) << 4;
    d = (d & 0xCC) >> 2 | (d & 0x33) << 2;
    d = (d & 0xAA) >> 1 | (d & 0x55) << 1;
    return d;
}

/**
 * @brief Reverses the bits in a uint8_t (MSB to LSB)
 * @param d   Data to reverse
 * @return  The reversed.
 *
 * Eg:   bitReverse(0b10000000) -> 0b00000001
 */
uint32_t bitReverseU32(uint32_t d)
{
    d = (d & 0xFFFF0000) >> 16 | (d & 0x0000FFFF) << 16;
    d = (d & 0xFF00FF00) >> 8  | (d & 0x00FF00FF) << 8;
    d = (d & 0xF0F0F0F0) >> 4  | (d & 0x0F0F0F0F) << 4;
    d = (d & 0xCCCCCCCC) >> 2  | (d & 0x33333333) << 2;
    d = (d & 0xAAAAAAAA) >> 1  | (d & 0x55555555) << 1;

     return d;
}



#ifdef UTIL_TEST_PROGRAM
int main()
{
    assert(bitReverseU32(0x12345678) == 0x1E6A2C48);
    assert(stringToMemorySize("") == 0);
    assert(stringToMemorySize("1") == 1);
    assert(stringToMemorySize("123GiB") == 123*1024*1024*1024LL);
    assert(stringToMemorySize("123 MiB") == 123*1024*1024);
    assert(stringToMemorySize("123KiB") == 123*1024);
    assert(stringToMemorySize("123G") == 123*1024*1024*1024LL);
    assert(stringToMemorySize("123 M") == 123*1024*1024);
    assert(stringToMemorySize(" 4 M ") == 4*1024*1024);
    assert(stringToMemorySize("123K") == 123*1024);
    assert(stringToMemorySize("123B") == 123);

    assert(sampleRateToText(10) == "10 sps");
    assert(sampleRateToText(12000) == "12 ksps");
    assert(sampleRateToText(12000000) == "12 Msps");

    assert(intToString(123) == "123");
    assert(intToString(123456) == "123'456");
    assert(intToString(1234567) == "1'234'567");
    assert(intToString(12345678) == "12'345'678");
    assert(intToString(0) == "0");


    printf("All ok\n");

    return 0;
}
#endif

