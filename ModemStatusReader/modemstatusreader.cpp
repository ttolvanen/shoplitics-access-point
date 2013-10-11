#include "modemstatusreader.h"

#ifndef Q_OS_WIN32
#include <sys/types.h>
#include <sys/socket.h>
#include <signal.h>
#endif

int ModemStatusReader::sigusr1Fd[] = {0,0};

ModemStatusReader::ModemStatusReader(const QString &portname, int queryInterval, QObject *parent) : QObject(parent)
{
    m_dataBuffer = new QByteArray();
    m_dataBuffer->reserve(100);
    m_3gPort = new QFile(portname, this);
    m_socketNotifier = NULL;
//    system("echo out > /sys/class/gpio/gpio20/direction");

    m_rssiCoarse  = 99;    ///< 99 == Disconnected
    m_rssi        = 99;    ///< 99 == Unknown
    m_networkType = 0;     ///< 0  == Disconnected(?)

    m_queryMode  = 0;
    m_commTimer  = new QTimer(this);
    QObject::connect(m_commTimer, SIGNAL(timeout()), this, SLOT(queryModem()));
    m_commTimer->setInterval(queryInterval);

#ifndef Q_OS_WIN32
    /// SIGTERM signal handler
    struct sigaction term;

    term.sa_handler = ModemStatusReader::usr1SignalHandler;
    sigemptyset(&term.sa_mask);
    term.sa_flags |= SA_RESTART;

    if (sigaction(SIGUSR1, &term, 0) <= 0)
    {
        if (!::socketpair(AF_UNIX, SOCK_STREAM, 0, sigusr1Fd))
        {
            m_sigUsr1 = new QSocketNotifier(sigusr1Fd[1], QSocketNotifier::Read, this);
            connect(m_sigUsr1, SIGNAL(activated(int)), this, SLOT(handleSigUsr1()));
        }
//        else
            //       qFatal("Couldn't create TERM socketpair");
    }
#endif
}

ModemStatusReader::~ModemStatusReader()
{
    close();
}


#ifndef Q_OS_WIN32
void ModemStatusReader::usr1SignalHandler(int)
{
    char a = 1;
    ::write(sigusr1Fd[0], &a, sizeof(a));
}

void ModemStatusReader::handleSigUsr1()
{
    m_sigUsr1->setEnabled(false);
    char tmp;
    ::read(sigusr1Fd[1], &tmp, sizeof(tmp));

    if(m_3gPort->isOpen())
    {
        emit rawOutput("Closing 3G serial port");
        close();
        emit current3GStatus(99, 99, 0);
    }
    else
    {
        emit rawOutput("Opening 3G serial port");
        open();
    }

    m_sigUsr1->setEnabled(true);
}
#endif


bool ModemStatusReader::open()
{
    if(!m_3gPort->isOpen())
    {
        /// Try to open serial connection
        if (m_3gPort->open(QIODevice::ReadWrite | QIODevice::Unbuffered))
        {
//            emit rawOutput("ModemStatusReader: Serial port successfully opened");
            m_socketNotifier = new QSocketNotifier(m_3gPort->handle(), QSocketNotifier::Read, this);
            /// If connection is successful then connect signal
            connect(m_socketNotifier, SIGNAL(activated(int)), this, SLOT(onReadyRead()));
            m_socketNotifier->setEnabled(true);
            /// Start query timer
            m_commTimer->start();
            return true;
        }
        else
        {
            //qDebug() << "NMEAReader: Serial port failed to open: " << m_3gPort->errorString();
            emit rawOutput("ModemStatusReader: Serial port failed to open: " + m_3gPort->errorString());
            return false;
        }
    }
    else
    {
        //qDebug() << "NMEAReader: Failed to open serial port. Connection already open.";
        emit rawOutput("ModemStatusReader: Failed to open serial port. Connection already open.");
        return true;
    }
}

void ModemStatusReader::close()
{
    m_commTimer->stop();
    if(m_socketNotifier != NULL)
    {
        QObject::disconnect(m_socketNotifier, SIGNAL(activated(int)), this, SLOT(onReadyRead()));
        m_socketNotifier->setEnabled(false);
        delete m_socketNotifier;
        m_socketNotifier = NULL;
    }
    m_3gPort->close();
}

void ModemStatusReader::queryModem()
{
    /// Send different queries depending of the m_queryMode variable
//    emit rawOutput("ModemStatusReader: Querying modem");
    if(m_queryMode == 0)
    {
        m_3gPort->write("AT^SIND?\r"/*, 9*/);
//        system("echo -e 'AT^SIND?\r' > /dev/ttyUSB2");
        m_queryMode = 1;
    }
    else
    {
        m_3gPort->write("AT+CSQ\r"/*, 7*/);
//        system("echo -e 'AT+CSQ\r' > /dev/ttyUSB2");
        m_queryMode = 0;
    }
//    emit rawOutput("ModemStatusReader: Query sent");
}

void ModemStatusReader::onReadyRead()
{
    char byte;
    if(m_3gPort->read(&byte, 1))
    {
        /// Check what we read. If it was carriage return discard it, if it was line feed parse the read line.
        /// Everything else we append to the buffer.
        if(byte == '\r')
        {
            /// Do nothing
        }
        else if(byte == '\n')
        {
//            emit rawOutput("Line read from modem " + *m_dataBuffer);
            /// Parse the data in the databuffer
            if(m_dataBuffer->contains("^SIND: "))
            {
                /// Check if the data contains the fields we want ("rssi,x,X" & psinfo,x,X")
                if(m_dataBuffer->contains("rssi,"))
                {
                    /// Coarse RSSI data (should be) received, parse it
                    int temp = m_dataBuffer->split(',').last().simplified().toInt();
//                    emit rawOutput("coarse rssi parsed " + QString::number(temp));

                    /// Sanity check
                    if((temp <= 5 && temp >= 0) || temp == 99)
                    {
                        m_rssiCoarse = temp;
                    }
                    /// Clear the buffer
                    m_dataBuffer->clear();
//                    emit current3GStatus(m_rssiCoarse, m_rssi, m_networkType);
                }
                else if(m_dataBuffer->contains("psinfo,"))
                {
                    /// Coarse RSSI data (should be) received, parse it
                    int temp = m_dataBuffer->split(',').last().simplified().toInt();
//                    emit rawOutput("network type parsed " + QString::number(temp));

                    /// Sanity check
                    if((temp <= 10 && temp >= 0) || temp == 99)
                    {
                        m_networkType = temp;
                    }
                    /// Clear the buffer and send the status
                    m_dataBuffer->clear();
                    emit current3GStatus(m_rssiCoarse, m_rssi, m_networkType);
                }
                else
                {
                    /// Not interested in this data, clear buffer
                    m_dataBuffer->clear();
                }
            }
            /// Check for the other response message ("+CSQ: XX,xx")
            else if(m_dataBuffer->contains("+CSQ: ") && m_dataBuffer->contains(','))
            {
                QList<QByteArray> list = m_dataBuffer->split(',');
                int temp = 50;
                foreach(QByteArray ba, list)
                {
                    if(ba.contains("+CSQ:"))
                    {
                        ba.replace("+CSQ: ", "");
                        temp = ba.toInt();
                        break;
                    }
                }

                /// Sanity check
                if((temp <= 31 && temp >= 0) || temp == 99)
                {
                    m_rssi = temp;
                }

//                emit rawOutput("Rssi parsed " + QString::number(m_rssi));
                /// Clear the buffer and send the status
                m_dataBuffer->clear();
                emit current3GStatus(m_rssiCoarse, m_rssi, m_networkType);
            }
            else
            {
                /// Not interested in this data, clear buffer
                m_dataBuffer->clear();
            }
        }
        else
        {
            /// Append byte to the buffer
            m_dataBuffer->append(byte);
        }
    }
}
