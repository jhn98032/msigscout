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
