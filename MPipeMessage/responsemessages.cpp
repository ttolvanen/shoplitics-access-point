#include "responsemessages.h"


/*************************************************************************
  * Response API - Base class for response messages
  ************************************************************************/
quint8 MPipe_Response_Message::getFlags() const
{
    return this->m_payload.data()[0];
}

QString MPipe_Response_Message::getSenderId() const
{
    QString id;
    if(this->m_payload.data()[0] & 0x01)
    {
        id = this->m_payload.mid(1, 2).toHex().toUpper();  /// VID
        while(id.length() < 4) id.prepend("0");
    }
    else
    {
        id = this->m_payload.mid(1, 8).toHex().toUpper();  /// UID
        while(id.length() < 16) id.prepend("0");
    }
    return id;
}

qint8 MPipe_Response_Message::getRSSI() const
{
    if(this->m_payload.data()[0] & 0x01) return this->m_payload.data()[3];
    else return this->m_payload.data()[9];
}

/*************************************************************************
  * Response API - ISF query response message
  ************************************************************************/
bool MPipe_Response_ISFQuery::getPayloadData(quint8& fileID, quint8& offset, QByteArray& data) const
{
    int dataStart;
    if(this->m_payload.data()[0] & 0x01) dataStart = 4;
    else dataStart = 10;

    if(this->m_payload.length() >= dataStart + 2)
    {
        quint8 length;
        fileID = (quint8)this->m_payload.data()[dataStart];
        offset = (quint8)this->m_payload.data()[dataStart+1];
        length = (quint8)this->m_payload.data()[dataStart+2];
        data   = this->m_payload.mid(dataStart+3, length);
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
    if(this->m_payload.data()[0] & 0x01) return new MPipeMessage(this->m_payload.right(this->m_payload.length() - 4));
    else                                 return new MPipeMessage(this->m_payload.right(this->m_payload.length() - 10));
}


/*************************************************************************
  * Response API - Shell command response
  ************************************************************************/
bool MPipe_Response_ShellCommand::getShellResponseData(quint8& sourcePort, quint8& destinationPort, QByteArray& data) const
{
    int dataStart;
    if(this->m_payload.data()[0] & 0x01) dataStart = 4;
    else dataStart = 10;

    if(this->m_payload.length() >= 6)
    {
        sourcePort      = (quint8)this->m_payload.data()[dataStart];
        destinationPort = (quint8)this->m_payload.data()[dataStart+1];
        data            = this->m_payload.right(m_payload.length() - dataStart+2);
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
