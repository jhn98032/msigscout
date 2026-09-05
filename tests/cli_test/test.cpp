#include <stdio.h>
#include <stdlib.h>
#include <libsigrok/libsigrok.h>
#include <assert.h>

#include <stdexcept>

#include <QVector>
#include <QStringList>

#include "sigrok.h"

#define DRIVER_TO_USE       "demo"


#include <time.h>



class SrDevice;
class SrDriver;
class Sigrok;



int main(int argc, char **argv) {
    
    Sigrok sr;

    Q_UNUSED(argc);
    Q_UNUSED(argv);


    QStringList driverList = sr.getDriverList();
    for(QString name : driverList)
    {
        // printf("Driver: %s\n", qPrintable(name));
    }

    QVector<SrDevice*> devList = sr.getDevices();

    SrDevice *dev = devList[0];


    printf("Using:%s\n", qPrintable(dev->getModelName()));

    // Open device and create session
    dev->open();


    QVector<uint64_t> slist = dev->getSupportedSampleRates();

    dev->setSampleRate(100e3);

    for(int chIdx = 0;chIdx < dev->getChannelCount();chIdx++)
    {
        dev->enableChannel(chIdx, false);
    }
    dev->enableChannel(3, true);
    dev->enableChannel(4, true);

    dev->dumpChannelInfo();

    dev->start();




    return 0;
}

