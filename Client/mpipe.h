#ifndef MPIPE_H
#define MPIPE_H

#include <QObject>
#include <QByteArray>
#include <QString>
#include <QDebug>
#include <QTime>
//#include <QElapsedTimer>
#include <qextserialport.h>
#include "common.h"
#include "mpipemessage.h"

#define NEW_AP
//#define ACK_ON
//#define VERBOSE_MODE

/// @todo If the ACKs are chosen to be used in the final product, then a timeout should be added for resending the last message if no ACK is received

class MPipe : public QObject
{
    Q_OBJECT
public:
    MPipe(QextSerialPort::QueryMode queryMode, bool useGPIO, QObject *parent = 0);
    MPipe(const QString & portName, QextSerialPort::QueryMode queryMode, bool useGPIO, QObject *parent = 0);
    ~MPipe();

private:
//    bool m_stop;
    QextSerialPort* m_serialPort;
    /// ALP sequence number
    quint16 m_seqNum;
#ifdef ACK_ON
    /// Last sent (non ACK) message
    MPipeMessage *m_lastSentMsg;
    /// ACK message
    MPipe_ACK *m_ackMsg;
#endif

    int m_readTryCount;

    bool m_useGPIO;

    bool startBytesOk(char*);

signals:
    /// Emitted when a message has been received from the serial port
    /// @note Should most likely be connected with Qt::Queuedconnection
    void messageReceived(const MPipeMessage& message);

    void logEvent(Client::EventType eventType, const QString &message, const QString &details);

    void rawOutput(const QString &output) const;

private slots:
    /// QExtSerialport readyRead-signal is connected to this slot.
    /// readyRead-signal is emitted everytime there is data to be read from the serialport
    void onReadyRead();

public slots:
    /// Sends an MPipe message via the serialport
    bool sendMessage(MPipeMessage& message);
    /// Set the serialport name
    void setPortName(const QString& portname);
    /// Get the serialport name
    QString portName() const;
    /// Set the serialport baud rate
    void setBaudrate(const BaudRateType& baudrate);
    /// Get the serialport baud rate
    BaudRateType baudrate() const;
    /// Set the RESET pin to 0, which causes the uC to turn off
    bool clearResetPin();

    bool open();
    void close();
    bool isOpen();

    bool reset();
};

#endif // MPIPE_H
