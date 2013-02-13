#include "beeper.h"

Beeper::Beeper(int gpioPin, int interval, QObject *parent) :
    QObject(parent)
{
    m_beeperGPIOPin = gpioPin;
    int retval = system(QString("echo out > /sys/class/gpio/gpio" + QString::number(m_beeperGPIOPin) + "/direction").toAscii().data());
    Q_UNUSED(retval);   /// To remove compile warnings
    m_beeperTimer = new QTimer(this);
    QObject::connect(m_beeperTimer, SIGNAL(timeout()), this, SLOT(stopBeep()));
    m_beeperTimer->setInterval(interval);
    m_beeperTimer->setSingleShot(true);
}

void Beeper::setInterval(int interval)
{
    m_beeperTimer->setInterval(interval);
}

int Beeper::interval() const
{
    return m_beeperTimer->interval();
}

void Beeper::stopBeep()
{
    int retval = system(QString("echo 0 > /sys/class/gpio/gpio" + QString::number(m_beeperGPIOPin) + "/value").toAscii().data());
    Q_UNUSED(retval);   /// To remove compile warnings
}

void Beeper::startBeep(int interval)
{
    int retval = system(QString("echo 1 > /sys/class/gpio/gpio" + QString::number(m_beeperGPIOPin) + "/value").toAscii().data());
    Q_UNUSED(retval);   /// To remove compile warnings
    if(interval < 0)
    {
        m_beeperTimer->start();
    }
    else
    {
        m_beeperTimer->start(interval);
    }
}
