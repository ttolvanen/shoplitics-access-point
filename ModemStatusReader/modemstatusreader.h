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

    static void usr1SignalHandler(int);

protected slots:
    void onReadyRead();
    void queryModem();

    void handleSigUsr1();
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

#ifndef Q_OS_WIN32
    /// These are used to handle the SIGUSR1 signal
    static int sigusr1Fd[2];
    QSocketNotifier *m_sigUsr1;
#endif
};

#endif // MODEMSTATUSREADER_H
