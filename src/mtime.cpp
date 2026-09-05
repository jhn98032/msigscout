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

#include "mtime.h"
#include <math.h>
#include "math.h"
#include "util.h"


MTime::MTime(int64_t numerator, int64_t denominator)
{
    m_t = (double)numerator / (double)denominator;
}



MTime::MTime(const MTime &t)
    : m_t(t.m_t)
{

}

MTime::MTime()
    : m_t(0.0)
{

}



MTime MTime::abs() const
{
    MTime t;
    if(m_t < 0)
        t.m_t = -m_t;
    else
        t.m_t = +m_t;
    return t;
}

QString MTime::toDeltaTimeString(int precision)
{
    return deltaTimeToString(m_t,precision);
}

MTime MTime::roundUsing(MTime unit) const
{
    double u = round(m_t / unit.m_t);
    MTime r;
    r.m_t = u*unit.m_t;
    return r;
}

int64_t MTime::multiplyToInt(int64_t d) const
{
    return nearbyint(m_t*d);
}

QString MTime::toString() const
{
    QString unit;
    QString str;
    double absDelta = fabs(m_t);
    double t = m_t;
    if(m_t == 0.0)
        return "0.0";
    if(absDelta > 100.0*1000.0)
    {
        unit = "minutes";
        t = (m_t/60.0);
    }
    else if(absDelta >= 1.0)
    {
        unit = "sec";
        t = m_t;
    }
    else if(absDelta >= 1.0e-3)
    {
        unit = "ms";
        t =  (m_t*1000.0);
    }
    else if(absDelta >= 1.0e-6)
    {
        unit = "us";
        t = (m_t*1.0e6);
    }
    else if(absDelta >= 1.0e-9)
    {
        unit = "ns";
        t = (m_t*1.0e9);
    }
    else
    {
        unit = "ns";
        t = (m_t*1.0e9);
    }
    str =  QString::asprintf("%.12f",  (t));


    // Remove trailing zeroes
    while(str.endsWith("0"))
        str = str.left(str.length()-1);

    // Remove '.' if it ends with it
    if(str.endsWith("."))
        str = str.left(str.length()-1);
    if(str.contains("."))
    {
        // Add so that there at multiples of 3 digits after '.'
        while((str.length() - str.indexOf('.')-1)%3 != 0)
            str += "0";

        QString str2 = str;
        int dotPos = str.indexOf('.');
        str.clear();
        for(int i = 0;i < str2.length();i++)
    {
            if(i != 0 && i < dotPos && (dotPos-i)%3 == 0)
                str += "´";
            if(dotPos+1 < i && (i-dotPos-1)%3 == 0)
                str += "´";

            str += str2[i];
    }
    }
    return str + " " + unit;
}

