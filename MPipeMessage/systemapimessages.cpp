#include "systemapimessages.h"

/*************************************************************************
  * System API - New ad-hoc session
  ************************************************************************/
MPipe_System_NewSession::MPipe_System_NewSession(bool respond)  : ALPMessage(ALP::DirID_System, ALP::DirCMD_NewSession, respond) {}

void MPipe_System_NewSession::setSessionData(quint8 channel, quint8 subnet, quint8 subnetMask,
                                             quint8 frameControlFlags, quint8 frameControlFlagMask, quint16 timeout, const QByteArray &dllsHeader)
{
    this->m_payload.clear();
    this->m_payload.append(channel);
    this->m_payload.append(subnet);
    this->m_payload.append(subnetMask);
    this->m_payload.append(frameControlFlags);
    this->m_payload.append(frameControlFlagMask);
    this->m_payload.append(*((quint8*)(&timeout)+1));
    this->m_payload.append(*(quint8*)&timeout);
    this->m_payload.append(dllsHeader);
}

bool MPipe_System_NewSession::getSessionData(quint8& channel, quint8& subnet, quint8& subnetMask,
                                             quint8& flags, quint8& flagMask, quint16& timeout, QByteArray &dllsHeader)
{
    if(this->m_payload.length() >= 8)
    {
        channel    = this->m_payload.data()[0];
        subnet     = this->m_payload.data()[1];
        subnetMask = this->m_payload.data()[2];
        flags      = this->m_payload.data()[3];
        flagMask   = this->m_payload.data()[4];
        timeout    = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[5]);
        dllsHeader = QByteArray(this->m_payload.data()+7, this->m_payload.length() - 7);
        return true;
    }
    else
    {
        channel    = 0;
        subnet     = 0;
        subnetMask = 0;
        flags      = 0;
        flagMask   = 0;
        timeout    = 0;
        dllsHeader.clear();
        return false;
    }
}

/*************************************************************************
  * System API - Open request
  ************************************************************************/
MPipe_System_OpenRequest::MPipe_System_OpenRequest(SystemAPI::Addressing addrOption, bool respond)
    : ALPMessage(ALP::DirID_System, ALP::DirCMD_OpenRequest, respond)
{
    this->m_payload.append((quint8)addrOption);
}

/// Unicast - VID
bool MPipe_System_OpenRequest::setVID(quint16 id)
{
    if((SystemAPI::Addressing)this->m_payload.data()[0] == SystemAPI::UNICAST)
    {
        this->m_payload.truncate(1); /// Clear message (keep addressing option byte)
        this->m_payload.append(2);   /// ID Length
        this->m_payload.append(*((quint8*)(&id)+1));
        this->m_payload.append(*(quint8*)&id);
        return true;
    }
    else return false;
}

/// Unicast - UID
bool MPipe_System_OpenRequest::setUID(quint64 id)
{
    if((SystemAPI::Addressing)this->m_payload.data()[0] == SystemAPI::UNICAST)
    {
        this->m_payload.truncate(1); /// Clear message (keep addressing option byte)
        this->m_payload.append(8);   /// ID Length
        this->m_payload.append(*((quint8*)(&id)+7));
        this->m_payload.append(*((quint8*)(&id)+6));
        this->m_payload.append(*((quint8*)(&id)+5));
        this->m_payload.append(*((quint8*)(&id)+4));
        this->m_payload.append(*((quint8*)(&id)+3));
        this->m_payload.append(*((quint8*)(&id)+2));
        this->m_payload.append(*((quint8*)(&id)+1));
        this->m_payload.append(*(quint8*)&id);
        return true;
    }
    else return false;
}

/// Anycast
/// @param hopCode Number of hops remaining, before forwarding must cease.
bool MPipe_System_OpenRequest::setAnycastData(const quint8 hopCode, const quint8 hopExt,
                                              const QByteArray& originID, const QByteArray& destID)
{
    if(this->m_payload.data()[0] == (char)SystemAPI::ANYCAST)
    {
        /// Check if the id's are of a correct length
        /// Id's should also be the same length
        if( (originID.length() == 0 || originID.length() == 2 || originID.length() == 8)
             && (destID.length() == 0 || destID.length() == 2 || destID.length() == 8)
             &&  destID.length() == originID.length())
        {
            this->m_payload.truncate(1); /// Clear message (keep addressing option byte)
            this->m_payload.append(hopCode);
            this->m_payload.append(hopExt);
            this->m_payload.append(originID.length());
            this->m_payload.append(originID);
            this->m_payload.append(destID.length());
            this->m_payload.append(destID);
            return true;
        }
        else return false;
    }
    else return false;
}

SystemAPI::Addressing MPipe_System_OpenRequest::getAddressOption()
{
    if(this->m_payload.length() > 0)
    {
        return (SystemAPI::Addressing)this->m_payload.data()[0];
    }
    else return SystemAPI::Unknown_Addressing;
}

/// Unicast
bool MPipe_System_OpenRequest::getID(QByteArray& id)
{
    if(((SystemAPI::Addressing)this->m_payload.data()[0] == SystemAPI::UNICAST)
            && (this->m_payload.length() >= 2))
    {
        id = this->m_payload.right(this->m_payload.data()[1]);
        return true;
    }
    else
    {
        id.clear();
        return false;
    }
}

/// Anycast
bool MPipe_System_OpenRequest::getAnycastData(quint8& hopCode, quint8& hopExt,
                                              QByteArray& originID, QByteArray& destID)
{
    if((this->m_payload.data()[0] == (char)SystemAPI::ANYCAST)
            && (this->m_payload.length() >= 4))
    {
        hopCode  = this->m_payload.data()[1];
        hopExt   = this->m_payload.data()[2];
        originID = this->m_payload.mid(4, this->m_payload.data()[3]);
        destID   = this->m_payload.right(this->m_payload.data()[4 + this->m_payload.data()[3]]);
        return true;
    }
    else
    {
        hopCode = 0;
        hopExt  = 0;
        originID.clear();
        destID.clear();
        return false;
    }
}

/*************************************************************************
  * System API - Close request
  ************************************************************************/
MPipe_System_CloseRequest::MPipe_System_CloseRequest(bool respond) : ALPMessage(ALP::DirID_System, ALP::DirCMD_CloseRequest, respond) {}

/*************************************************************************
  * System API - Start dialog
  ************************************************************************/
MPipe_System_StartDialog::MPipe_System_StartDialog(bool respond) : ALPMessage(ALP::DirID_System, ALP::DirCMD_StartDialog, respond) {}

/*************************************************************************
  * System API - Start flood
  ************************************************************************/
MPipe_System_StartFlood::MPipe_System_StartFlood(quint16 duration, bool respond) : ALPMessage(ALP::DirID_System, ALP::DirCMD_StartFlood, respond)
{
    this->m_payload.append(*((quint8*)(&duration)+1));
    this->m_payload.append(*(quint8*)&duration);
}

/*************************************************************************
  * System API - Response
  ************************************************************************/
quint16 MPipe_System_Response::retVal() const
{
    if(this->m_payload.length() >= 2)
    {
        return qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[0]);
    }
    else return 0xFFFF;
}
