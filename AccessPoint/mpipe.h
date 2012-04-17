#ifndef MPIPE_H
#define MPIPE_H

#include <QObject>
#include <QByteArray>
#include <QString>
#include <qextserialport.h>
//#include "extras.h"

class MPipe : public QObject
{
    Q_OBJECT

    Q_CLASSINFO("D-Bus Interface", "com.agaidi.AccessPoint.MPipe")
    Q_PROPERTY(QString portName READ portName WRITE setPort)
    Q_PROPERTY(BaudRateType baudrate READ baudrate WRITE setBaudrate)
public:
    MPipe(QextSerialPort::QueryMode queryMode, QObject *parent = 0);
    MPipe(const QString & portName, QextSerialPort::QueryMode queryMode, QObject *parent = 0);
    ~MPipe();



private:
    bool _stop;
    QextSerialPort* _serialPort;

    bool startBytesOk(char*);

signals:
    void logEvent(/* e_eventType,*/ const QString& );
    /// Emitted when a message has been received from the serial port
    void messageReceived(const QByteArray& message);
    /// Emitted when any data has been received from the serial port
    void dataReceived(const QByteArray& data);
    /// Emitted when a sync message has been received from the serial port
    void syncMessageReceived();
private slots:
    /// QExtSerialport readyRead-signal is connected to this slot.
    /// readyRead-signal is emitted everytime there is data to be read from the serialport
    void onReadyRead();

public slots:
    /// Sends an MPipe message via the serialport
    bool sendMessage(const QByteArray& message);
    /// Set the serialport name
    void setPort(const QString& portname);
    /// Get the serialport name
    QString portName() const;
    /// Set the serialport baud rate
    void setBaudrate(const BaudRateType& baudrate);
    /// Get the serialport baud rate
    BaudRateType baudrate() const;
    /// Blocking read in a infinite loop. Sends all read data to be parsed somewhere else.
    void startRead();

    bool open();
    void close();
    bool isOpen();

};

#endif // MPIPE_H
