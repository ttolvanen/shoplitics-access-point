#ifndef NMEAREADER_H
#define NMEAREADER_H

#include <QVariantList>
#include <QDebug>
#include <QFile>
#include <QSocketNotifier>
//#include "qextserialport.h"

class NMEAReader : public QObject
{
    Q_OBJECT
public:
    NMEAReader(const QString &portname, QObject* parent = 0);
    bool open();
    void close();

protected slots:
    void onReadyRead();
    void parseBuffer();

signals:
    void receivedNMEA(const QVariantMap &nmea);

private:
    bool gprmcStartBytesOk(const char *data);
//    bool readSegment(QString &buffer);


    QFile *m_nmeaPort;
    QSocketNotifier *m_socketNotifier;
    QByteArray *m_dataBuffer;
//    QLinkedList<char> m_dataBuffer;
//    char *m_readBuffer;
//    bool m_dataNotParsed;   /// This is probably completely unnecessary
//    int m_readPtr;
//    int m_writePtr;
//    QextSerialPort *m_nmeaPort;
};

#endif // NMEAREADER_H
