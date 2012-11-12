#include "nmeareader.h"


NMEAReader::NMEAReader(const QString &portname)
{
    m_nmeaPort = new QextSerialPort(portname);
    m_nmeaPort->setBaudRate(BAUD115200);
    m_nmeaPort->setFlowControl(FLOW_OFF);
    m_nmeaPort->setParity(PAR_NONE);
    m_nmeaPort->setDataBits(DATA_8);
    m_nmeaPort->setStopBits(STOP_1);
    m_nmeaPort->setParent(this);
}


bool NMEAReader::open()
{
    if(!m_nmeaPort->isOpen())
    {
        /// Try to open serial connection
        if (m_nmeaPort->open(QIODevice::ReadOnly) == true)
        {
            /// If connection is successful then connect signals
            connect(m_nmeaPort, SIGNAL(readyRead()), this, SLOT(onReadyRead()));
            return true;
        }
        else
        {
            QString temp = m_nmeaPort->errorString();
            qDebug() << temp;
            emit logEvent("NMEAReader: Serial port failed to open: " + m_serialPort->errorString());
            return false;
        }
    }
    else
    {
        qDebug() << "NMEAReader: Failed to open serial port. Connection already open.";
        return true;
    }
}


void NMEAReader::onReadyRead()
{
    qDebug() << "Data read from NMEA port:" << m_nmeaPort->readAll();
}
