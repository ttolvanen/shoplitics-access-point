#include "mpipe.h"

#define FOOTERLENGTH 4
//#define ACK_ON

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

    m_lastSentMsg = new MPipeMessage(0, ALP::DirID_null, ALP::DirCMD_ACK, false);    /// Temporary dummy message
#ifdef ACK_ON
    m_ackMsg      = new MPipe_ACK(true);
#endif
    m_seqNum      = 0;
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

    m_lastSentMsg = new MPipeMessage(0, ALP::DirID_null, ALP::DirCMD_ACK, false);    /// Temporary dummy message
#ifdef ACK_ON
    m_ackMsg      = new MPipe_ACK(true);
#endif
    m_seqNum      = 0;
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
            connect(m_serialPort, SIGNAL(readyRead()), this, SLOT(onReadyRead()));
            if(m_useGPIO)
            {
                int retval = 0;
                retval = system("echo out > /sys/class/gpio/gpio10/direction");
                /// Set RTS/TEST
                retval = system("echo 1   > /sys/class/gpio/gpio10/value");
                Client::SleeperThread::usleep(20);
                /// Clear RTS/TEST
                retval = system("echo 0   > /sys/class/gpio/gpio10/value");

                retval = system("echo out > /sys/class/gpio/gpio186/direction");
                Client::SleeperThread::usleep(20);
//                /// Clear RTS/TEST
//                retval = system("echo 0   > /sys/class/gpio/gpio10/value");
//                Client::SleeperThread::usleep(20);
                /// Clear DTR/RESET
                retval = system("echo 0   > /sys/class/gpio/gpio186/value");
                Client::SleeperThread::usleep(2000);
//                /// Set RTS/TEST
//                retval = system("echo 1   > /sys/class/gpio/gpio10/value");
                Client::SleeperThread::usleep(20);
                /// Set DTR/RESET
                retval = system("echo 1   > /sys/class/gpio/gpio186/value");
                Client::SleeperThread::usleep(20);
//                /// Clear RTS/TEST
//                retval = system("echo 0   > /sys/class/gpio/gpio10/value");
//                Client::SleeperThread::usleep(5000);

                retval = system("echo in > /sys/class/gpio/gpio10/direction");
                retval = system("echo in > /sys/class/gpio/gpio186/direction");
                Client::SleeperThread::msleep(1000);

                retval = system("echo out > /sys/class/gpio/gpio10/direction");
                /// Set RTS/TEST
                retval = system("echo 1   > /sys/class/gpio/gpio10/value");
                Client::SleeperThread::usleep(20);
                /// Clear RTS/TEST
                retval = system("echo 0   > /sys/class/gpio/gpio10/value");

                retval = system("echo out > /sys/class/gpio/gpio186/direction");
                Client::SleeperThread::usleep(20);
//                /// Clear RTS/TEST
//                retval = system("echo 0   > /sys/class/gpio/gpio10/value");
//                Client::SleeperThread::usleep(20);
                /// Clear DTR/RESET
                retval = system("echo 0   > /sys/class/gpio/gpio186/value");
                Client::SleeperThread::usleep(2000);
//                /// Set RTS/TEST
//                retval = system("echo 1   > /sys/class/gpio/gpio10/value");
                Client::SleeperThread::usleep(20);
                /// Set DTR/RESET
                retval = system("echo 1   > /sys/class/gpio/gpio186/value");
                Client::SleeperThread::usleep(20);
//                /// Clear RTS/TEST
//                retval = system("echo 0   > /sys/class/gpio/gpio10/value");
//                Client::SleeperThread::usleep(5000);

                retval = system("echo in > /sys/class/gpio/gpio10/direction");
                retval = system("echo in > /sys/class/gpio/gpio186/direction");
                Client::SleeperThread::msleep(1000);
            }
            else
            {
                m_serialPort->setDtr(true);
                Client::SleeperThread::usleep(2000);
                m_serialPort->setRts(false);
                Client::SleeperThread::usleep(20);
                m_serialPort->setDtr(false);
                m_serialPort->setRts(true);
            }

            emit logEvent("MPipe: Serial port opened");
            return true;
        }
        else
        {
            QString temp = m_serialPort->errorString();
            qDebug() << temp;
            emit logEvent("MPipe: Serial port failed to open: " + m_serialPort->errorString());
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
    /// Disconnect signals
    QObject::disconnect(m_serialPort);
    m_serialPort->close();
    qDebug() << "MPipe: Connection closed";
}

bool MPipe::isOpen()
{
    return m_serialPort->isOpen();
}

void MPipe::onReadyRead()
{
    int timeout = 0;
    char temp[266];
    /// @test For debugging purposes
    QString errorData;
    /// Check if there is enough data in the serial port to read the start byte & payload length
    while(m_serialPort->bytesAvailable() > 4)
    {
        errorData.clear();
        /// Check for correct start bytes
        while(!startBytesOk(m_serialPort->peek(4).data()))
        {
            if(m_serialPort->bytesAvailable() <= 4)
            {
                emit logEvent("MPipe: A proper start byte could not be found in the buffer");
                qDebug() << "MPipe: A proper start byte could not be found in the buffer";
                if(!errorData.isEmpty())
                {
                    qDebug() << "MPipe: Received error data:" << errorData;
                }
                return;
            }
            errorData.append("0x" + QString::number(m_serialPort->read(1).data()[0], 16) + " ");  /// Remove a byte from the buffer
        }

        /// Parse the payload length from the header & read the rest of the message
        quint16 msgLength = 6 + m_serialPort->peek(3)[2] + FOOTERLENGTH;
        if(m_serialPort->bytesAvailable() < msgLength)
        {
            /// The whole message is not yet available
//                if(++timeout > 2000)    //TODO: Remove/change this

//                {
//                    emit logEvent("MPipe: Timeout while waiting for the whole message to appear in the buffer");
//                    qDebug() << "MPipe: Timeout while waiting for the whole message to appear in the buffer";
            return;
//                }
//                else
//                {
//                    /// Go back to the start of the while-loop
//                    continue;
//                }
        }

        /// Read the whole message
        int dataRead = 0;
        int dataLeft = msgLength;
        /// Reset timeout
        timeout = 0;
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
                    qDebug() << "Received ACK from mpipe (seqnum " << msg.sequenceNumber() << ")";
                    /// @todo report ACK OK?
                }
                else
                {
                    qDebug() << "Received NACK from mpipe (seqnum " << msg.sequenceNumber() << "), resending last message";
//                        emit logEvent("MPipe: Received NACK from mpipe (seqnum " + QString::number(msg.sequenceNumber()) + "), resending last message");
                    /// NACK received, resend last message (change seqnum & recalculate crc?)
                    /// @todo Add some sort of timeout
                    m_serialPort->write(m_lastSentMsg->toByteArray());
                }
            }
            else
            {
                if(msg.checkCrc())
                {
                    qDebug() << "Received message from mpipe (seqnum "   << msg.sequenceNumber() << "DirID: "
                             << QString::number(msg.DirectiveID(), 16)  << " DirCMD: "
                             << QString::number(msg.DirectiveCMD(), 16) << "), sending ACK";
                    /// TESTING
//                    if(msg.sequenceNumber() == 6)
//                    {
//                      qDebug() << "TEST";
//                    }

                    /// CRC OK, send ACK and relay message to higher levels
                    m_ackMsg->setACKState(true);
                    m_ackMsg->setSequenceNumber(msg.sequenceNumber());
                    m_ackMsg->calculateCrc();
                    m_serialPort->write(m_ackMsg->toByteArray());
                    emit messageReceived(msg);
                }
                else
                {
                    qDebug() << "CRC failed (seqnum " << msg.sequenceNumber() << "), sending NACK";
//                    emit logEvent("MPipe: CRC failed (seqnum " + QString::number(msg.sequenceNumber()) + "), sending NACK");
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
                QString msghex;
                for(int i = 0; i < msg.length() - 4; i++)
                {
                    msghex.append("0x" + QString::number((quint8)msg.toByteArray().data()[i], 16) + " ");
                }
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ": Received message from mpipe (seqnum " << msg.sequenceNumber() << "): " << msghex;

//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ": Received message from mpipe (seqnum "   << msg.sequenceNumber() << "DirID: "
//                         << QString::number(msg.DirectiveID(), 16)  << " DirCMD: "
//                         << QString::number(msg.DirectiveCMD(), 16) << ")";

                emit messageReceived(msg);
            }
            else
            {
                emit logEvent("MPipe: Received message CRC failed (ACKs disabled)");
            }
#endif
        }
        else
        {
            qDebug() << "MPipe: Failed to read all available data from the serial port";
        }
    }

    if(!errorData.isEmpty())
    {
        qDebug() << "MPipe: Received error data:" << errorData;
    }
}


void MPipe::setPortName(const QString& port)
{
    this->m_serialPort->setPortName(port);
    qDebug() << "Port set to:" << port;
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
    /// @todo Do we need some sort of "ACKPending"-state to let the onReadyRead slot know if we are waiting for an ACK?
    message.setSequenceNumber(m_seqNum++);
    message.calculateCrc();
    QString msg;
    for(int i = 0; i < message.length() - 4; i++)
    {
        msg.append("0x" + QString::number((quint8)message.toByteArray().data()[i], 16) + " ");
    }
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ": Sending message to mpipe (seqnum " << message.sequenceNumber() << ")   : " << msg;

    if(m_serialPort->write(message.toByteArray()) < message.length())
    {
        emit logEvent("Could not write data to serial port. " + m_serialPort->errorString());
        return false;
    }
    else
    {
        delete m_lastSentMsg;
        m_lastSentMsg = new MPipeMessage(message.toByteArray());    /// Super optimized code...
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
