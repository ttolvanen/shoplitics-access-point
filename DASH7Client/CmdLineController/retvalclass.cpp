#include "retvalclass.h"

RetValClass::RetValClass(QObject *parent) : QObject(parent)
{
//    m_jobrunning = false;
    m_state = State_Idle;
}

RetValClass::RetValClass(com::agaidi::BasicCommunication *comm, com::agaidi::DisplayDevice *disp, com::agaidi::DASH7Endpoint *endpoint, QImage *image, QObject *parent) : QObject(parent)
{
    this->m_comm = comm;
    this->m_disp = disp;
    this->m_endpoint = endpoint;
//    m_jobrunning = false;
//    m_state = State_NewImagePending;
    m_state = State_NewImagePending;

    m_image = image;

//    QFile imageFile("data");
//    imageFile.open(QFile::WriteOnly | QFile::Truncate);
//    imageFile.write((char*)image->bits(), image->byteCount());
//    imageFile.flush();
//    imageFile.close();

    /// Remove possible extra 0-bytes from end of each line
    if((m_image->bytesPerLine() - (m_image->width() / 8)) > 0)
    {
        /// Allocate memory for the QByteArray beforehand
        m_imageData.reserve((m_image->width() / 8) * m_image->height() + 1);
        for(int i = 0; i < m_image->height(); i++)
        {
            m_imageData.append((char*)m_image->scanLine(i), (m_image->width() / 8));
        }
    }
    else
    {
#if QT_VERSION >= 0x040700
        m_imageData.setRawData((char*)m_image->bits(), m_image->byteCount());
#else
        m_imageData.append((char*)m_image->bits(), m_image->byteCount());
#endif
    }

    DataCompressor::compressData(0x02, m_imageData);
//    QObject::connect(this, SIGNAL(setFlags(uchar)), comm, SLOT())


//    /// Add header bytes to the payload data
//    /// Compression
//    m_imageData.prepend((char)0x02);
//    /// Depth
//    m_imageData.prepend((char)m_image->depth());
//    /// Height
//    ushort temp = m_image->height();
//    m_imageData.prepend(*(quint8*)&temp);
//    m_imageData.prepend(*((quint8*)(&temp)+1));
//    /// Width
//    temp = m_image->width();
//    m_imageData.prepend(*(quint8*)&temp);
//    m_imageData.prepend(*((quint8*)(&temp)+1));
//    /// Size
//    quint32 size = m_imageData.size() + 4;
//    m_imageData.prepend(*(quint8*)&size);
//    m_imageData.prepend(*((quint8*)(&size)+1));
//    m_imageData.prepend(*((quint8*)(&size)+2));
//    m_imageData.prepend(*((quint8*)(&size)+3));


    m_listenTimer = new QTimer(this);
    /// Connect timeout signal
    m_listenTimer->setSingleShot(true);
    QObject::connect(m_listenTimer, SIGNAL(timeout()), this, SLOT(error()));
}


void RetValClass::startTimer(int interval)
{
    m_listenTimer->start(interval);
}
