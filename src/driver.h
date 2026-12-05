#ifndef DRIVER_H
#define DRIVER_H

#include <QObject>

#include "device.h"

class Driver : public QObject
{
    Q_OBJECT
public:
    explicit Driver(QObject *parent = nullptr);

    virtual ~Driver()  {}

    virtual QVector<Device*> getDevices() = 0;

};


#endif // DRIVER_H
