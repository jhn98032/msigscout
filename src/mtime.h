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

#ifndef TIME_H
#define TIME_H

#include <QString>


class MTime
{
public:
    MTime(int64_t numerator, int64_t denominator);
    MTime(const MTime &t);
    MTime();


    double toSeconds() const { return m_t; }


    static MTime fromSecondsDouble(double t)
    {
        MTime m;
        m.m_t = t;
        return m;
    }

    static MTime fromSecondsInt(int t)
    {
        MTime m;
        m.m_t = t;
        return m;
    }
    static MTime fromSeconds(int numerator, int denominator)
    {
        MTime m(numerator, denominator);
        return m;
    }
    static MTime zero()
    {
        return MTime();
    }

    QString toString() const;

    bool isZero() const
    {
        return m_t <= 0.0 ? true : false;
    }

    MTime roundUsing(MTime unit) const;

    void setToZero()
    {
        m_t = 0.0;
    }
    MTime divideBy(int d) const
    {
        MTime m;
        m.m_t = m_t/d;
        return m;
    }
    MTime multiplyBy(double d) const
    {
        MTime m;
        m.m_t = m_t*d;
        return m;
    }
    int divideToInt(double d) const
    {
        return m_t/d;
    }
    int64_t multiplyToInt(int64_t d) const;


    /**
 * @brief Returns a string for a given sample time.
 * @param sampleT       The time in seconds since the start of sampling.
 * @return The string.
 */
    QString sampleTimeToString() const
    {
        return QString::asprintf("%.3fs",  m_t);
    }

    // overload the + operator
    friend MTime operator + (const MTime& obj1, const MTime& obj2) {
        MTime temp;
        temp.m_t = obj1.m_t + obj2.m_t;
        return temp;
    }
    // overload the - operator
    friend MTime operator - (const MTime& obj1, const MTime& obj2) {
        MTime temp;
        temp.m_t = obj1.m_t - obj2.m_t;
        return temp;
    }

    MTime operator - () {
        MTime m;
        m.m_t = -m_t;
        return m;
    }

    MTime& operator+=(const MTime& v)
    {
        m_t += v.m_t;
        return *this; // return the result by reference
    }
    MTime& operator-=(const MTime& v)
    {
        m_t -= v.m_t;
        return *this; // return the result by reference
    }

    MTime& operator=(const MTime& v)
    {
        m_t = v.m_t;
        return *this; // return the result by reference
    }

    friend bool operator<(const MTime& l, const MTime& r)
    {
        return l.m_t < r.m_t;
    }
    friend bool operator<=(const MTime& l, const MTime& r)
    {
        return l.m_t <= r.m_t;
    }
    QString toDeltaTimeString(int precision = 1);


    MTime abs() const;

private:

    double m_t;
};

#endif // TIME_H
