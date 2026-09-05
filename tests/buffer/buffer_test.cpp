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

#include "buffer.h"
#include "circularbuffer.h"


void testBinBuffer()
{


    // isEmpty(), getSampleCount(), append()
    BinBuffer b;
    assert(b.isEmpty() == true);
    b.append(true);
    b.append(true);
    b.append(false);
    assert(b.isEmpty() == false);
    assert(b.getSampleCount() == 3);
    assert(b.getAt(0) == true);
    assert(b.getAt(1) == true);
    assert(b.getAt(2) == false);
    assert(b.getSample(0, 2) == SigState::Both);

    for(int i = 0;i < 8;i++)
        b.append(false);
    b.append(true);
    assert(b.getSampleCount() == 12);
    assert(b.getAt(10) == false);
    assert(b.getAt(11) == true);





    assert(b.getSampleCount() == 12);
    // trimLeft()
    b.trimLeft(2);
    assert(b.getSampleCount() == 10);
    assert(b.getAt(0) == false);
    // trimRight()
    b.trimRight(1);
    assert(b.getSampleCount() == 9);


    // clear()
    b.clear();
    assert(b.getSampleCount() == 0);

}


void testCircularBuffer()
{
    CircularBuffer<char> b;
    assert(b.getSize() == 0);
    for(int i = 0;i < 2000;i++)
    {
        char v = i%256;
        b.append(v);
        if(i == 2)
        {
            assert(b.getSize() == 3);

        }
    }
    assert(b.getSize() == 2000);

    for(int i = 0;i < 2000;i++)
    {
        char expectedV = i%256;
        assert(b.getAt(i) == expectedV);
    }


    assert(b.getSize() == 2000);
    b.removeFirst();
    assert(b.getAt(0) == 1);
    b.append(88);
    assert(b.getLast() == 88);
    assert(b.getSize() == 2000);

}


int main(int argc, char **argv)
{
    Q_UNUSED(argc);
    Q_UNUSED(argv);

    testBinBuffer();

    testCircularBuffer();



    return 0;
}

