#ifndef SYNC_H
#define SYNC_H

#include <QObject>

class Sync : public QObject
{
    /// @note Preliminary!

    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.agaidi.Sync")
    Q_PROPERTY(quint8 period READ period WRITE setPeriod)
    Q_PROPERTY(qint64 initialTime READ initialTime WRITE setInitialTime)
    Q_PROPERTY(bool isMaster READ isMaster WRITE setIsMaster)
    /// @todo sync params
    Q_PROPERTY(quint8 channel READ channel WRITE setChannel)

public:
    explicit Sync(QObject *parent = 0);

    inline quint8 period() const { return m_period; }
    void setPeriod(const quint8 period) { m_period = period; }
    qint64 initialTime() const { return m_initialTime; }
    void setInitialTime(const qint64 time) { m_initialTime = time; }
    bool isMaster() const { return m_isMaster; }
    void setIsMaster(const bool state) { m_isMaster = state; }
    quint8 channel() const { return m_channel; }
    void setChannel(const quint8 channel) { m_channel = channel ;}

signals:

public slots:
    void enable();
    void disable();
    void setClock();

private:
    quint8 m_period;
    qint64 m_initialTime;
    bool   m_isMaster;
    quint8 m_channel;
};

#endif // SYNC_H
