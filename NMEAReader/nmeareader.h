#ifndef NMEAREADER_H
#define NMEAREADER_H

#include <QVariantList>
#include "qextserialport.h"

class NMEAReader : public QObject
{
    Q_OBJECT
public:
    NMEAReader(const QString &portname);
    bool open();

protected slots:
    void onReadyRead();

signals:
    void receivedNMEA(const QVariantList &nmea);

private:
    QextSerialPort *m_nmeaPort;
};

#endif // NMEAREADER_H
