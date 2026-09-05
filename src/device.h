#ifndef DEVICE_H
#define DEVICE_H

#include <QObject>

class Device : public QObject
{
    Q_OBJECT
public:
    explicit Device(QObject *parent = nullptr);






    void sendStop();
    void sendStart();

    enum State { RUNNING, STOPPED};

    bool isRunning() const { return m_running; }
    Device::State getState();

private:
    void timerEvent(QTimerEvent *event);


signals:
    void onNewData();
    void onStateChanged();

public:
    bool m_running;

};

#endif // DEVICE_H
