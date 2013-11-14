#include "nmeareader.h"


NMEAReader::NMEAReader(const QString &portname, QObject *parent) : QObject(parent)
{
    m_dataBuffer = new QByteArray();
    m_dataBuffer->reserve(100);
    m_nmeaPort = new QFile(portname, this);
    m_socketNotifier = NULL;
    system("echo out > /sys/class/gpio/gpio20/direction");
}


bool NMEAReader::open()
{
    if(!m_nmeaPort->isOpen())
    {
        /// Try to open serial connection
        if (m_nmeaPort->open(QIODevice::ReadOnly | QIODevice::Unbuffered))
        {
            m_socketNotifier = new QSocketNotifier(m_nmeaPort->handle(), QSocketNotifier::Read, this);
            /// If connection is successful then connect signal
            connect(m_socketNotifier, SIGNAL(activated(int)), this, SLOT(onReadyRead()));
            m_socketNotifier->setEnabled(true);
            return true;
        }
        else
        {
            //qDebug() << "NMEAReader: Serial port failed to open: " << m_nmeaPort->errorString();
            return false;
        }
    }
    else
    {
        //qDebug() << "NMEAReader: Failed to open serial port. Connection already open.";
        return true;
    }
}

void NMEAReader::close()
{
    if(m_socketNotifier != NULL)
    {
        QObject::disconnect(m_socketNotifier, SIGNAL(activated(int)), this, SLOT(onReadyRead()));
        m_socketNotifier->setEnabled(false);
        delete m_socketNotifier;
        m_socketNotifier = NULL;
    }
    m_nmeaPort->close();
}


void NMEAReader::onReadyRead()
{
    char byte;
    if(m_nmeaPort->read(&byte, 1))
    {
        /// Check what we read. If it was '$' don't append it to the buffer, instead parse the buffer
        if(byte == '$')
        {
            /// Check if there actually is any data in the buffer
            if(!m_dataBuffer->isEmpty())
            {
                parseBuffer();
                m_dataBuffer->clear();
            }
        }
        else
        {
            m_dataBuffer->append(byte);
        }
    }
}

void NMEAReader::parseBuffer()
{
    /// Remove newlines
    m_dataBuffer->replace('\r', "");
    m_dataBuffer->replace('\n', "");
    if(gprmcStartBytesOk(m_dataBuffer->data()))
    {
        /// GPRMC "row" found, split it into separate data & checksum byte arrays
        QList<QByteArray> gprmcRow = m_dataBuffer->split('*');
        if(gprmcRow.count() != 2)
        {
            return;  /// Something wrong with the data, abort
        }

        /// Split the data into separate data elements
        QList<QByteArray> gprmcData = gprmcRow.at(0).split(',');

        /// Check if there is enough data elements in the list
        if(gprmcData.count() >= 12)
        {
            /// Calculate and check the checksum
            /// Get the length of the data portion of the row
            int datalength = gprmcRow.at(0).length();
            const char *dataPtr = gprmcRow.at(0).data();
            int checksum = 0;
            for(int i=0; i<datalength; i++)
            {
                checksum ^= dataPtr[i];
            }

            if(checksum != gprmcRow.at(1).toInt(0, 16))
            {
                return;
            }

            QVariantMap nmeaMsg;
            nmeaMsg.insert("TimeStamp", gprmcData.at(1).split('.').at(0));  /// Discard possible milliseconds-part in the timestamp
            nmeaMsg.insert("Validity", gprmcData.at(2));
            nmeaMsg.insert("Latitude", gprmcData.at(3)+","+gprmcData.at(4));
            nmeaMsg.insert("Longitude", gprmcData.at(5)+","+gprmcData.at(6));
            nmeaMsg.insert("Speed", gprmcData.at(7));
            nmeaMsg.insert("Course", gprmcData.at(8));
            nmeaMsg.insert("DateStamp", gprmcData.at(9));

            if(gprmcData.at(10).isEmpty() || gprmcData.at(11).isEmpty())
            {
                /// No variation
                nmeaMsg.insert("Variation", "");
            }
            else
            {
                nmeaMsg.insert("Variation", gprmcData.at(10)+","+gprmcData.at(11));
            }

            /// Check if there is a "Mode" element in the data
            if(gprmcData.count() >= 13) nmeaMsg.insert("Mode", gprmcData.at(12));
            else nmeaMsg.insert("Mode", "");
            nmeaMsg.insert("Checksum", gprmcRow.at(1));
            emit receivedNMEA(nmeaMsg);

            /// Check if the GPS fix state and set the status LED accordingly
            if(gprmcData.at(2) == "A")
            {
                system("echo 1 > /sys/class/gpio/gpio20/value");
            }
            else
            {
                system("echo 0 > /sys/class/gpio/gpio20/value");
            }
        }
    }
}


bool NMEAReader::gprmcStartBytesOk(const char* data)
{
    if(data[0] != 'G') return false;
    if(data[1] != 'P') return false;
    if(data[2] != 'R') return false;
    if(data[3] != 'M') return false;
    if(data[4] != 'C') return false;
    if(data[5] != ',') return false;
    return true;
}

