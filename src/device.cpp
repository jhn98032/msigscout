#include "device.h"

#include <QDebug>
#include <QTimerEvent>



Device::Device(QObject *parent)
    : QObject{parent}
{
    startTimer(100);
    m_running = false;

}

void Device::sendStop()
{
    m_running = false;

    emit onStateChanged();
}

void Device::sendStart()
{
    m_running = true;

    emit onStateChanged();
}

Device::State Device::getState()
{
    if(m_running)
        return RUNNING;
    return STOPPED;
}

void Device::timerEvent(QTimerEvent *event)
{
    Q_UNUSED(event);

    //qDebug() << "Timer ID:" << event->timerId();

    if(m_running)
        emit onNewData();
}
