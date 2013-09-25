#include "modemstatusreader.h"


ModemStatusReader::ModemStatusReader(const QString &portname, int queryInterval, QObject *parent) : QObject(parent)
{
    m_dataBuffer = new QByteArray();
    m_dataBuffer->reserve(100);
    m_3gPort = new QFile(portname, this);
    m_socketNotifier = NULL;
    system("echo out > /sys/class/gpio/gpio20/direction");

    m_rssiCoarse  = 99;    ///< 99 == Disconnected
    m_rssi        = 99;    ///< 99 == Unknown
    m_networkType = 0;     ///< 0  == Disconnected(?)

    m_queryMode  = 0;
    m_commTimer  = new QTimer(this);
    QObject::connect(m_commTimer, SIGNAL(timeout()), this, SLOT(queryModem()));
    m_commTimer->setInterval(queryInterval);

}


bool ModemStatusReader::open()
{
    if(!m_3gPort->isOpen())
    {
        /// Try to open serial connection
        if (m_3gPort->open(QIODevice::ReadWrite | QIODevice::Unbuffered))
        {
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
    if(m_queryMode == 0)
    {
        m_3gPort->write("AT^SIND?");
        m_queryMode = 1;
    }
    else
    {
        m_3gPort->write("AT+CSQ");
        m_queryMode = 0;
    }
}

void ModemStatusReader::onReadyRead()
{
    m_dataBuffer->append(m_3gPort->readAll());
    /// Remove newlines
    m_dataBuffer->replace('\r', "");
    m_dataBuffer->replace('\n', "");
    emit rawOutput("Data read from Modem: " + *m_dataBuffer);
    /// Check what data we read
    if(m_dataBuffer->contains("SIND:"))
    {
        /// Check if the data contains the fields we want ("rssi,x,X" & psinfo,x,X")
        if(m_dataBuffer->contains("rssi,") && m_dataBuffer->contains("psinfo,"))
        {
            /// Data necessary data (should be) received, parse it
            m_dataBuffer->replace("SIND: ", "");
            QList<QByteArray> statusList = m_dataBuffer->split('^');

            foreach(QByteArray status, statusList)
            {
                if(status.startsWith("rssi"))
                {
                    m_rssiCoarse = status.split(',').last().toInt();
                }
                else if(status.startsWith("psinfo"))
                {
                    m_networkType = status.split(',').last().toInt();
                }
            }
            /// Clear the buffer and send data
            m_dataBuffer->clear();
            emit current3GStatus(m_rssiCoarse, m_rssi, m_networkType);
        }
    }
    /// Check for the other response message ("+CSQ: XX,xx")
    else if(m_dataBuffer->contains("+CSQ:") && m_dataBuffer->contains(','))
    {
        QList<QByteArray> list = m_dataBuffer->split(',');
        foreach(QByteArray ba, list)
        {
            if(ba.contains("+CSQ:"))
            {
                ba.replace("+CSQ: ", "");
                m_rssi = ba.toInt();
                break;
            }
        }
        m_dataBuffer->clear();
        emit current3GStatus(m_rssiCoarse, m_rssi, m_networkType);
    }
}
