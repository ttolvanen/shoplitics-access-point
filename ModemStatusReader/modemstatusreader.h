#ifndef MODEMSTATUSREADER_H
#define MODEMSTATUSREADER_H

#include <QVariantList>
#include <QDebug>
#include <QFile>
#include <QSocketNotifier>
#include <QTimer>

class ModemStatusReader : public QObject
{
    Q_OBJECT
public:
    ModemStatusReader(const QString &portname, int queryInterval, QObject* parent = 0);
    ~ModemStatusReader();
    bool open();
    void close();

protected slots:
    void onReadyRead();
    void queryModem();

signals:
    void current3GStatus(int rssiCoarse, int rssi, int networkType);
    void rawOutput(const QString &str);

private:
    bool gprmcStartBytesOk(const char *data);


    QFile *m_3gPort;
    QSocketNotifier *m_socketNotifier;
    QByteArray *m_dataBuffer;

    QTimer *m_commTimer;
    int m_queryMode;

    int m_rssiCoarse;
    int m_rssi;
    int m_networkType;
};

#endif // MODEMSTATUSREADER_H
