#include "loggermessages.h"

Client::EventType MPipe_Logger_APEvent::eventType()
{
    /// Check if there is enough data to make this a proper APEvent message
    if(m_payload.length() >= 6)
    {
        return (Client::EventType)m_payload.data()[0];
    }
    else return (Client::EventType)-1;
}

quint32 MPipe_Logger_APEvent::eventCode()
{
    /// Check if there is enough data to make this a proper APEvent message
    if(m_payload.length() >= 6)
    {
        return qFromBigEndian<quint32>((uchar*)m_payload.data()+1);
    }
    else return 0;
}

QString MPipe_Logger_APEvent::message()
{
    /// Check if there is enough data to make this a proper APEvent message
    if(m_payload.length() >= 6)
    {
        qint8 length = m_payload.data()[5];
        if(length)
        {
            return m_payload.mid(6, length);
        }
        else return "";
    }
    else return "";
}

//QString MPipe_Logger_APEvent::details()
//{
//    /// Check if there is enough data to make this a proper APEvent message
//    if(m_payload.length() >= 3)
//    {
//        qint8 msgLength = m_payload.data()[1];
//        qint8 detLength = m_payload.data()[2 + msgLength];
//        return m_payload.mid(3 + msgLength, detLength);
//    }
//    else return "";
//}
