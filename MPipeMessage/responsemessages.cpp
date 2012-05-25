#include "responsemessages.h"


/*************************************************************************
  * Response API - Base class for response messages
  ************************************************************************/
quint64 MPipe_Response_Message::getID() const
{
    return qFromBigEndian<quint64>((uchar*)&this->m_payload.data()[0]);
}

quint8 MPipe_Response_Message::getRSSI() const
{
    return this->m_payload.data()[8];
}

/*************************************************************************
  * Response API - ISF query response message
  ************************************************************************/
bool MPipe_Response_ISFQuery::getPayloadData(quint8& fileID, quint8& offset, QByteArray& data)
{
    if(this->m_payload.length() >= 11)
    {
        quint8 length;
        fileID = (quint8)this->m_payload.data()[9];
        offset = (quint8)this->m_payload.data()[10];
        length = (quint8)this->m_payload.data()[11];
        data   = this->m_payload.mid(12, length);
        return true;
    }
    else
    {
        fileID = 0;
        offset = 0;
        data.clear();
        return false;
    }
}

/*************************************************************************
  * Response API - Datastream response message
  ************************************************************************/
MPipeMessage* MPipe_Response_Datastream::getResponseALP() const
{
    return new MPipeMessage(this->m_payload.right(this->m_payload.length() - 9));
}


/*************************************************************************
  * Response API - Shell command response
  ************************************************************************/
bool MPipe_Response_ShellCommand::getShellResponseData(quint8& sourcePort, quint8& destinationPort, QByteArray& data)
{
    if(this->m_payload.length() >= 10)
    {
        sourcePort      = (quint8)this->m_payload.data()[9];
        destinationPort = (quint8)this->m_payload.data()[10];
        data            = this->m_payload.right(m_payload.length() - 11);
        return true;
    }
    else
    {
        sourcePort      = 0;
        destinationPort = 0;
        data.clear();
        return false;
    }
}

/*************************************************************************
  * Response API - Announcement of file message
  ************************************************************************/
//quint8 MPipe_AnnouncementOfFile::getFlags() const
//{
//    return this->m_payload.data()[12];
//}

//quint8 MPipe_AnnouncementOfFile::getVoltage() const
//{
//    return this->m_payload.data()[13];
//}
