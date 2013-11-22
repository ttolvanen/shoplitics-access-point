#include "mpipe.h"

#define FOOTERLENGTH 4
#define HEADERLENGTH 6

MPipe::MPipe(QextSerialPort::QueryMode queryMode, bool useGPIO, QObject *parent):
        QObject(parent)
{
    m_useGPIO = useGPIO;
    /// Set serial port parameters
    this->m_serialPort = new QextSerialPort("", queryMode);
    m_serialPort->setBaudRate(BAUD921600);
    m_serialPort->setFlowControl(FLOW_OFF);
    m_serialPort->setParity(PAR_NONE);
    m_serialPort->setDataBits(DATA_8);
    m_serialPort->setStopBits(STOP_1);
    m_serialPort->setParent(this);

#ifdef ACK_ON
    m_lastSentMsg = new MPipeMessage(0, ALP::DirID_Null, ALP::DirCMD_ACK, false);    /// Temporary dummy message
    m_ackMsg      = new MPipe_ACK(true);
#endif
    m_seqNum      = 0;
    m_readTryCount = 0;
}

MPipe::MPipe(const QString & portName, QextSerialPort::QueryMode queryMode, bool useGPIO, QObject *parent):
        QObject(parent)
{
    m_useGPIO = useGPIO;
    /// Set serial port parameters
    this->m_serialPort = new QextSerialPort(portName, queryMode);
    m_serialPort->setBaudRate(BAUD921600);
    m_serialPort->setFlowControl(FLOW_OFF);
    m_serialPort->setParity(PAR_NONE);
    m_serialPort->setDataBits(DATA_8);
    m_serialPort->setStopBits(STOP_1);
    m_serialPort->setParent(this);

#ifdef ACK_ON
    m_lastSentMsg = new MPipeMessage(0, ALP::DirID_Null, ALP::DirCMD_ACK, false);    /// Temporary dummy message
    m_ackMsg      = new MPipe_ACK(true);
#endif
    m_seqNum      = 0;
    m_readTryCount = 0;
}

MPipe::~MPipe()
{
    this->close();
}

bool MPipe::open()
{
    if(!m_serialPort->isOpen())
    {
        /// Try to open serial connection
        if (m_serialPort->open(QIODevice::ReadWrite) == true)
        {
            /// If connection is successful then connect signals
            connect(m_serialPort, SIGNAL(readyRead()), this, SLOT(onReadyRead()), Qt::UniqueConnection);

//            reset();

//            emit logEvent("MPipe: Serial port opened");
            return true;
        }
        else
        {
//            QString temp = m_serialPort->errorString();
#ifdef USE_UI
            emit rawOutput("MPipe error: " + m_serialPort->errorString());
#else
            qDebug() << m_serialPort->errorString();
#endif
//            emit logEvent("MPipe: Serial port failed to open: " + m_serialPort->errorString());
            return false;
        }
    }
    else
    {
#ifdef USE_UI
        emit rawOutput("MPipe error: connection already open");
#else
        qDebug() << "connection already open";
#endif
        return true;
    }
}

void MPipe::close()
{
    /// Disconnect signals
    QObject::disconnect(m_serialPort);
    m_serialPort->close();
    m_readTryCount = 0;
#ifdef USE_UI
    emit rawOutput("MPipe: Connection closed");
#else
    qDebug() << "MPipe: Connection closed";
#endif
}

bool MPipe::isOpen()
{
    return m_serialPort->isOpen();
}

bool MPipe::reset()
{
    /// Send a reset sequence to the uC
    if(m_useGPIO)
    {
        int retval = 0;
#ifdef NEW_AP
        retval = system("echo out   > /sys/class/gpio/gpio0/direction");
        if(retval < 0) return false;
        Client::SleeperThread::usleep(1000);
        /// Clear DTR/RESET
        retval = system("echo 0   > /sys/class/gpio/gpio0/value");
        if(retval < 0) return false;
        Client::SleeperThread::usleep(1000);
        /// Set DTR/RESET
        retval = system("echo 1   > /sys/class/gpio/gpio0/value");
        if(retval < 0) return false;
//        Client::SleeperThread::usleep(1000);
        retval = system("echo in   > /sys/class/gpio/gpio0/direction");
        if(retval < 0) return false;
#else
        retval = system("echo out   > /sys/class/gpio/gpio186/direction");
        if(retval < 0) return false;
        Client::SleeperThread::usleep(1000);
        /// Clear DTR/RESET
        retval = system("echo 0   > /sys/class/gpio/gpio186/value");
        if(retval < 0) return false;
        Client::SleeperThread::usleep(1000);
        /// Set DTR/RESET
        retval = system("echo 1   > /sys/class/gpio/gpio186/value");
        if(retval < 0) return false;
//        Client::SleeperThread::usleep(1000);
        retval = system("echo in   > /sys/class/gpio/gpio186/direction");
        if(retval < 0) return false;
#endif
        return true;
    }
    else
    {
        m_serialPort->setDtr(true);
        Client::SleeperThread::usleep(2000);
//        m_serialPort->setRts(false);
//        Client::SleeperThread::usleep(20);
        m_serialPort->setDtr(false);
//        m_serialPort->setRts(true);
        return true;
    }
}

bool MPipe::clearResetPin()
{
    /// Set RESET pin to 0
    if(m_useGPIO)
    {
        int retval = 0;
#ifdef NEW_AP
        retval = system("echo out   > /sys/class/gpio/gpio0/direction");
        if(retval < 0) return false;
        Client::SleeperThread::usleep(1000);
        /// Clear DTR/RESET
        retval = system("echo 0   > /sys/class/gpio/gpio0/value");
        if(retval < 0) return false;
#else
        retval = system("echo out   > /sys/class/gpio/gpio186/direction");
        if(retval < 0) return false;
        Client::SleeperThread::usleep(1000);
        /// Clear DTR/RESET
        retval = system("echo 0   > /sys/class/gpio/gpio186/value");
        if(retval < 0) return false;
#endif
        return true;
    }
    else
    {
        m_serialPort->setDtr(true);
        return true;
    }
}

void MPipe::onReadyRead()
{
//    if(m_useGPIO)
//    {
//        if(++m_readTryCount > 50)
//        {
////            qDebug() << "MPipe: readFailCount > 50, flushing serial port & resetting CC430";
//            emit logEvent(Client::ErrorEvent, "Resetting the CC430", "MPipe::onReadyRead called 50 times unsuccessfully");
//            m_readTryCount = 0;
//            close();
//            Client::SleeperThread::msleep(10);
//            open();
//            m_serialPort->flush();
//            reset();
//            return;
//        }
//    }
//    else if(++m_readTryCount > 500)
//    {
////        qDebug() << "MPipe: readFailCount > 500, flushing serial port & resetting CC430";
//        emit logEvent(Client::ErrorEvent, "Resetting the CC430", "MPipe::onReadyRead called 500 times unsuccessfully");
//        m_readTryCount = 0;
//        close();
//        Client::SleeperThread::msleep(10);
//        open();
//        m_serialPort->flush();
//        reset();
//        return;
//    }
    int timeout = 0;
    char temp[266];
    /// @test For debugging purposes
    QString errorData;
    /// Check if there is enough data in the serial port to read the start byte & payload length
    while(m_serialPort->bytesAvailable() > 4)
    {
        /// Check for correct start byte(s)
        while(!startBytesOk(m_serialPort->peek(4).data()))
        {
            if(m_serialPort->bytesAvailable() <= 4)
            {
#ifdef USE_UI
                emit rawOutput("MPipe error: A proper start byte could not be found in the buffer");
#else
                qDebug() << "MPipe: A proper start byte could not be found in the buffer";
#endif
                if(!errorData.isEmpty())
                {
#ifdef USE_UI
                    emit rawOutput("MPipe error: Received error data: " + errorData);
#else
                    qDebug() << "MPipe: Received error data:" << errorData;
#endif
                }
                return;
            }
            errorData.append("0x" + QString::number((quint8)m_serialPort->read(1).data()[0], 16) + " ");  /// Remove a byte from the buffer
        }

        /// Parse the payload length from the header & read the rest of the message
        quint16 msgLength = HEADERLENGTH + (quint8)m_serialPort->peek(3).data()[2] + FOOTERLENGTH;
        if(m_serialPort->bytesAvailable() < msgLength)
        {
            /// The whole message is not yet available
            if(!errorData.isEmpty())
            {
#ifdef USE_UI
                emit rawOutput("MPipe error: Received error data: " + errorData);
#else
                qDebug() << "MPipe: Received error data:" << errorData;
#endif
            }
            return;
        }

        int dataRead = 0;
        int dataLeft = msgLength;
        /// Reset timeout
        timeout = 0;
        /// Read the message
        do
        {
            dataRead = m_serialPort->read(temp + (msgLength - dataLeft), dataLeft);
            dataLeft -= dataRead;
        } while((dataLeft > 0) && (++timeout < 10));

        timeout = 0;
        /// Check if we managed to read the whole message
        if(dataLeft <= 0)
        {

            MPipeMessage msg(QByteArray::fromRawData(temp, msgLength));
#ifdef ACK_ON
            /// Check if message is OK and send ACK/NACK
            /// No ACKs or NACKs for logger messages or Inventory responses!
            if(msg.DirectiveID() == ALP::DirID_Logger || (msg.DirectiveID() == ALP::DirID_Response &&
                                                          msg.DirectiveCMD() == ALP::DirCMD_InventoryResponse))
            {
                emit messageReceived(msg);
            }
            else if(msg.DirectiveID() == ALP::DirID_null)   /// Don't check CRC for ACKs/NACKs (?)
            {
                if(msg.DirectiveCMD() == ALP::DirCMD_ACK)
                {
//                    qDebug() << "Received ACK from mpipe (seqnum " << msg.sequenceNumber() << ")";
                    /// @todo report ACK OK?
                }
                else
                {
//                    qDebug() << "Received NACK from mpipe (seqnum " << msg.sequenceNumber() << "), resending last message";
                    /// NACK received, resend last message (change seqnum & recalculate crc?)
                    /// @todo Add some sort of timeout
                    m_serialPort->write(m_lastSentMsg->toByteArray());
                }
            }
            else
            {
                if(msg.checkCrc())
                {
//                    qDebug() << "Received message from mpipe (seqnum "   << msg.sequenceNumber() << "DirID: "
//                             << QString::number(msg.DirectiveID(), 16)  << " DirCMD: "
//                             << QString::number(msg.DirectiveCMD(), 16) << "), sending ACK";

                    /// CRC OK, send ACK and relay message to higher levels
                    m_ackMsg->setACKState(true);
                    m_ackMsg->setSequenceNumber(msg.sequenceNumber());
                    m_ackMsg->calculateCrc();
                    m_serialPort->write(m_ackMsg->toByteArray());
                    emit messageReceived(msg);
                }
                else
                {
//                    qDebug() << "CRC failed (seqnum " << msg.sequenceNumber() << "), sending NACK";
                    /// CRC Failed, send NACK
                    /// @todo Add some sort of timeout
                    m_ackMsg->setACKState(false);
                    m_ackMsg->setSequenceNumber(msg.sequenceNumber());
                    m_ackMsg->calculateCrc();
                    m_serialPort->write(m_ackMsg->toByteArray());
                }
            }

#else
            /// ACKs disabled, just emit messageReceived if crc is OK (otherwise ignore?)
            if(msg.checkCrc())
            {
                errorData.clear();
                m_readTryCount = 0;
#ifdef VERBOSE_MODE
                QString msghex;
                for(int i = 0; i < msg.length() - 4; i++)
                {
                    msghex.append("0x" + QString::number((quint8)msg.toByteArray().data()[i], 16) + " ");
                }
#ifdef USE_UI
                emit rawOutput("MPipe: Received message from mpipe: " + msghex);
#else
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ": Received message from mpipe (seqnum " << msg.sequenceNumber() << "): " << msghex;
#endif
#endif  //VERBOSE_MODE

                emit messageReceived(msg);
            }
            else
            {
#ifdef USE_UI
                emit rawOutput("MPipe error: Received message CRC failed (ACKs disabled)");
#else
                qDebug() << "MPipe: Received message CRC failed (ACKs disabled)";
#endif
            }
#endif
        }
        else
        {
#ifdef USE_UI
            emit rawOutput("MPipe error: Failed to read all available data from the serial port");
#else
            qDebug() << "MPipe: Failed to read all available data from the serial port";
#endif
        }
    }

    if(!errorData.isEmpty())
    {
#ifdef USE_UI
        emit rawOutput("MPipe error: Received error data: " + errorData);
#else
        qDebug() << "MPipe: Received error data:" << errorData;
#endif
    }
}


void MPipe::setPortName(const QString& port)
{
    this->m_serialPort->setPortName(port);
//    qDebug() << "Port set to:" << port;
}

QString MPipe::portName(void) const
{
    return this->m_serialPort->portName();
}

void MPipe::setBaudrate(const BaudRateType& baud)
{
    m_serialPort->setBaudRate(baud);
}

BaudRateType MPipe::baudrate() const
{
    return m_serialPort->baudRate();
}

bool MPipe::sendMessage(MPipeMessage& message)
{
    message.setSequenceNumber(m_seqNum++);
    message.calculateCrc();
#ifdef VERBOSE_MODE
    QString msg;
    for(int i = 0; i < message.length() - 4; i++)
    {
        msg.append("0x" + QString::number((quint8)message.toByteArray().data()[i], 16) + " ");
    }
#ifdef USE_UI
    emit rawOutput("MPipe: Sending message to mpipe: " + msg);
#else
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ": Sending message to mpipe (seqnum " << message.sequenceNumber() << ")   : " << msg;
#endif
#endif  //VERBOSE_MODE

/// Looks like the QextSerialPort::write returns zero every time on Windows platforms so we can't check the return value
#ifdef Q_OS_WIN32
    m_serialPort->write(message.toByteArray());
    return true;
#else
    if(m_serialPort->write(message.toByteArray()) < message.length())
    {
#ifdef USE_UI
        emit rawOutput("MPipe error: Could not write data to serial port. " + m_serialPort->errorString());
#else
        qDebug() << "Could not write data to serial port. " << m_serialPort->errorString();
#endif
        return false;
    }
    else
    {
#ifdef ACK_ON
        delete m_lastSentMsg;
        m_lastSentMsg = new MPipeMessage(message.toByteArray());    /// Super optimized code...
#endif
        return true;
    }
#endif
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
