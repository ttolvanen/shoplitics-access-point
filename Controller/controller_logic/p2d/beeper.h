#ifndef BEEPER_H
#define BEEPER_H

#include <QObject>
#include <QTimer>

class Beeper : public QObject
{
    Q_OBJECT
public:
    explicit Beeper(int gpioPin, int interval, QObject *parent = 0);

    void setInterval(int interval);
    int interval() const;
    
public slots:
    void stopBeep();
    void startBeep(int interval = -1);

private:
    int m_beeperGPIOPin;
    QTimer *m_beeperTimer;
};

#endif // BEEPER_H
