#include "mpipe.h"
#include <QString>
#include <QDebug>
//#include "ftdi.h"

#define FOOTERLENGTH 4

MPipe::MPipe(QextSerialPort::QueryMode queryMode, QObject *parent):
        QObject(parent)
{
    this->_serialPort = new QextSerialPort("", queryMode);
    _serialPort->setBaudRate(BAUD115200);
    _serialPort->setFlowControl(FLOW_OFF);
    _serialPort->setParity(PAR_NONE);
    _serialPort->setDataBits(DATA_8);
    _serialPort->setStopBits(STOP_1);
    _serialPort->setParent(this);

/*
    int ret;
    struct ftdi_context ftdic;
    if (ftdi_init(&ftdic) < 0)
    {
        qFatal("ftdi_init failed");
    }

    if ((ret = ftdi_usb_open(&ftdic, 0x0403, 0x6001)) < 0)
    {
        qFatal("unable to open ftdi device");
        //%d (%s)\n", ret, ftdi_get_error_string(&ftdic));
    }

    unsigned int temp = 0;
    if(ftdi_write_data_get_chunksize(&ftdic, &temp) < 0)
    {
        qFatal("unable to get write chunk size");
    }
    qDebug() << "Write chunk size: " << temp;
    temp = 0;
    if(ftdi_read_data_get_chunksize(&ftdic, &temp) < 0)
    {
        qFatal("unable to get read chunk size");
    }
    qDebug() << "Read chunk size: " << temp;
    unsigned char temp2 = 0;
    if(ftdi_get_latency_timer(&ftdic, &temp2) < 0)
    {
        qFatal("unable to get latency timer value");
    }
    qDebug() << "Latency timer value: " << temp2;

    if ((ret = ftdi_usb_close(&ftdic)) < 0)
    {
        qFatal("unable to close ftdi device");
        //: %d (%s)\n", ret, ftdi_get_error_string(&ftdic));
    }

    ftdi_deinit(&ftdic);*/
}

MPipe::MPipe(const QString & portName, QextSerialPort::QueryMode queryMode, QObject *parent):
        QObject(parent)
{
    /// Set serial port parameters
    this->_serialPort = new QextSerialPort(portName, queryMode);
    _serialPort->setBaudRate(BAUD115200);
    _serialPort->setFlowControl(FLOW_OFF);
    _serialPort->setParity(PAR_NONE);
    _serialPort->setDataBits(DATA_8);
    _serialPort->setStopBits(STOP_1);
    _serialPort->setParent(this);
}

MPipe::~MPipe()
{
    _serialPort->close();
}

bool MPipe::open()
{
    if(!_serialPort->isOpen())
    {
        /// Try to open serial connection
        if (_serialPort->open(QIODevice::ReadWrite) == true)
        {
            /// If connection is successful then connect signals
            connect(_serialPort, SIGNAL(readyRead()), this, SLOT(onReadyRead()));
            return true;
        }
        else
        {
            QString temp = _serialPort->errorString();
            qDebug() << temp;
            emit logEvent("Serial port failed to open: " + _serialPort->errorString());
            return false;
        }
    }
    else
    {
        qDebug() << "connection already open";
        return true;
    }
}

void MPipe::close()
{
    QObject::disconnect(_serialPort);
    _serialPort->close();
}

bool MPipe::isOpen()
{
    return _serialPort->isOpen();
}

void MPipe::onReadyRead()
{
//    QByteArray bytes;
    int timeout = 0;
    char temp[266];
    /// Check if there is enough data in the serial port to read the start byte & payload length
//    if(_serialPort->bytesAvailable() < 4)
//    {
//        return;
//    }

    while(_serialPort->bytesAvailable() > 4)
    {
//        timeout = 0;
        /// Check for a correct start bytes
        while(!startBytesOk(_serialPort->peek(4).data()))
        {
//            if(!_serialPort->read(&temp, 1))
            if(_serialPort->bytesAvailable() <= 4)
            {
                emit logEvent("MPipe: A proper start byte could not be found in the buffer");
                return;
            }
            _serialPort->read(1);  //Remove a byte from the buffer
        }

        /// Check second byte (should be 0)
        /// Don't discard the whole message like this!
        /// Even if this byte is incorrect we still need to retrieve the whole message and then send a NACK
//        if(serialPort->peek(2)[1] != 0)
//        {
//            serialPort->read(1);
//        }
//        else
//        {
            //Parse the payload length from the header & read the rest of the message
            quint16 msgLength = 6 + _serialPort->peek(3)[2] + FOOTERLENGTH;
            if(_serialPort->bytesAvailable() < msgLength)
            {
                //The whole message is not yet available
                if(++timeout > 2000)    //TODO: Remove/change this
                {
                    emit logEvent("MPipe: Timeout while waiting for the whole message to appear in the buffer");
                    return;
                }
                else
                {
                    timeout = 0;
                    continue;
                }
            }
//            bytes.resize(msgLength);

            /// Read the whole message
//            int read = _serialPort->read(temp, msgLength);

//            if(read == msgLength)
//            {
//                /// The whole message was read succesfully, forward it for parsing
//                emit messageReceived(QByteArray::fromRawData(temp, msgLength));
//            }
//            else
//            {
//                emit logEvent("MPipe: Failed to read the whole message");
//            }

            int dataRead = 0;
            int dataLeft = msgLength;
            timeout = 0;
            do
            {
                dataRead = _serialPort->read(temp + (msgLength - dataLeft), dataLeft);
                dataLeft -= dataRead;
            } while((dataLeft > 0) && (++timeout < 5));
            if(timeout >= 5)
            {
                timeout = 0;
            }
//            if(msgLength > 0) /// Check if we managed to read thw whole message
//            {
                qDebug() << "Received message from mpipe";
                emit messageReceived(QByteArray::fromRawData(temp, msgLength/*6 + temp[2] + FOOTERLENGTH*/));
//            }
//        }
    }
}

void MPipe::startRead()
{
    _stop = false;
//    QByteArray temp;
    char temp[256];
    int readBytes;
    while(!_stop)
    {
        /*if(_serialPort->bytesAvailable() == 0)
        {
            _serialPort->waitForReadyRead(10000);
            continue;
        }*/
        //temp = _serialPort->readAll();
        readBytes = _serialPort->read(temp, 255);
        if(readBytes > 0)
        {
            emit dataReceived(QByteArray::fromRawData(temp, readBytes));
//            temp.clear();
        }
    }
}

void MPipe::setPort(const QString& port)
{
    this->_serialPort->setPortName(port);
    qDebug() << "Port set to:" << port;
}

QString MPipe::portName(void) const
{
    return this->_serialPort->portName();
}

void MPipe::setBaudrate(const BaudRateType& baud)
{
    _serialPort->setBaudRate(baud);
}

BaudRateType MPipe::baudrate() const
{
    return _serialPort->baudRate();
}

bool MPipe::sendMessage(const QByteArray &bytes)
{
    QString msg;
    for(int i = 0; i < bytes.length() - 4; i++)
    {
        msg.append("0x" + QString::number((quint8)bytes.data()[i], 16) + " ");
    }
    qDebug() << "Sending message to mpipe: " << msg;
    if(_serialPort->write(bytes) < bytes.length())
    {
        emit logEvent("Could not write data. " + _serialPort->errorString());
        return false;
    }
    else
    {
        return true;
    }
}

bool MPipe::startBytesOk(char *data)
{
    /// Check start byte
    if((data[0] & 0x1F) != 0x1D)
    {
        if((data[0] & 0x9F) != 0x16)
        {
            return false;
        }
    }
    /// Check type length (always zero)
    if(data[1] != 0) return false;
    /// Check ID length (always 2)
    if(data[3] != 2) return false;
    return true;
}
