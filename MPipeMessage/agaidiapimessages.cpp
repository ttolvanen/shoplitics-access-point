#include "agaidiapimessages.h"

MPipe_Agaidi_SendDataMessage::MPipe_Agaidi_SendDataMessage(bool respond) : ALPMessage(ALP::DirID_Agaidi, ALP::DirCMD_SendData, respond)
{
}

/// UNICAST, VID,
void MPipe_Agaidi_SendDataMessage::setUnicastData(quint8 channel, quint8 subnet, quint8 subnetMask, quint8 flags, quint8 flagMask, quint16 timeout,
             QByteArray dllsHeader, quint16 id,
             quint16 respTimeout, QByteArray respChanList,
             quint8 sourcePort, quint8 destPort, QByteArray shellData)
{
    this->m_payload.clear();
    this->m_payload.append(channel);
    this->m_payload.append(subnet);
    this->m_payload.append(subnetMask);
    this->m_payload.append(flags);
    this->m_payload.append(flagMask);
    this->m_payload.append(*((quint8*)(&timeout)+1));
    this->m_payload.append(*(quint8*)&timeout);
    this->m_payload.append(dllsHeader);
    this->m_payload.append((char)SystemAPI::UNICAST);
    this->m_payload.append(2);   /// ID Length
    this->m_payload.append(*((quint8*)(&id)+1));
    this->m_payload.append(*(quint8*)&id);
    this->m_payload.append(*((quint8*)(&respTimeout)+1));
    this->m_payload.append(*(quint8*)&respTimeout);
    if(respChanList.length() > 8)
    {
        respChanList.truncate(7);
    }
    this->m_payload.append((quint8)respChanList.length());
    this->m_payload.append(respChanList);
    this->m_payload.append(sourcePort);
    this->m_payload.append(destPort);
    this->m_payload.append((char)shellData.length());
    this->m_payload.append(shellData);
}

/// UNICAST, UID,
void MPipe_Agaidi_SendDataMessage::setUnicastData(quint8 channel, quint8 subnet, quint8 subnetMask, quint8 flags, quint8 flagMask, quint16 timeout,
             QByteArray dllsHeader, quint64 id,
             quint16 respTimeout, QByteArray respChanList,
             quint8 sourcePort, quint8 destPort, QByteArray shellData)
{
    this->m_payload.clear();
    this->m_payload.append(channel);
    this->m_payload.append(subnet);
    this->m_payload.append(subnetMask);
    this->m_payload.append(flags);
    this->m_payload.append(flagMask);
    this->m_payload.append(*((quint8*)(&timeout)+1));
    this->m_payload.append(*(quint8*)&timeout);
    this->m_payload.append(dllsHeader);
    this->m_payload.append((char)SystemAPI::UNICAST);
    this->m_payload.append(8);   /// ID Length
    this->m_payload.append(*((quint8*)(&id)+7));
    this->m_payload.append(*((quint8*)(&id)+6));
    this->m_payload.append(*((quint8*)(&id)+5));
    this->m_payload.append(*((quint8*)(&id)+4));
    this->m_payload.append(*((quint8*)(&id)+3));
    this->m_payload.append(*((quint8*)(&id)+2));
    this->m_payload.append(*((quint8*)(&id)+1));
    this->m_payload.append(*(quint8*)&id);
    this->m_payload.append(*((quint8*)(&respTimeout)+1));
    this->m_payload.append(*(quint8*)&respTimeout);
    if(respChanList.length() > 8)
    {
        respChanList.truncate(7);
    }
    this->m_payload.append((quint8)respChanList.length());
    this->m_payload.append(respChanList);
    this->m_payload.append(sourcePort);
    this->m_payload.append(destPort);
    this->m_payload.append((char)shellData.length());
    this->m_payload.append(shellData);
}

/// UNICAST, VID/UID,
void MPipe_Agaidi_SendDataMessage::setUnicastData(quint8 channel, quint8 subnet, quint8 subnetMask, quint8 flags, quint8 flagMask, quint16 timeout,
             QByteArray dllsHeader, QString id,
             quint16 respTimeout, QByteArray respChanList,
             quint8 sourcePort, quint8 destPort, QByteArray shellData)
{
    this->m_payload.clear();
    this->m_payload.append(channel);
    this->m_payload.append(subnet);
    this->m_payload.append(subnetMask);
    this->m_payload.append(flags);
    this->m_payload.append(flagMask);
    this->m_payload.append(*((quint8*)(&timeout)+1));
    this->m_payload.append(*(quint8*)&timeout);
    this->m_payload.append(dllsHeader);
    this->m_payload.append((char)SystemAPI::UNICAST);
    if(id.length() % 2) id.prepend(0);
    this->m_payload.append((quint8)id.length() / 2);   /// ID Length
//    this->m_payload.append(*((quint8*)(&id)+1));
//    this->m_payload.append(*(quint8*)&id);
    for(int i = 0; i < id.length(); i+=2)
    {
        this->m_payload.append(id.mid(i,2).toUShort(0,16));
    }

    this->m_payload.append(*((quint8*)(&respTimeout)+1));
    this->m_payload.append(*(quint8*)&respTimeout);
    if(respChanList.length() > 8)
    {
        respChanList.truncate(7);
    }
    this->m_payload.append((quint8)respChanList.length());
    this->m_payload.append(respChanList);
    this->m_payload.append(sourcePort);
    this->m_payload.append(destPort);
    this->m_payload.append((char)shellData.length());
    this->m_payload.append(shellData);
}

/// BROADCAST
void MPipe_Agaidi_SendDataMessage::setBroadcastData(quint8 channel, quint8 subnet, quint8 subnetMask, quint8 flags, quint8 flagMask, quint16 timeout,
             QByteArray dllsHeader, quint16 respTimeout, QByteArray respChanList,
             quint8 sourcePort, quint8 destPort, QByteArray shellData)
{
    this->m_payload.clear();
    this->m_payload.append(channel);
    this->m_payload.append(subnet);
    this->m_payload.append(subnetMask);
    this->m_payload.append(flags);
    this->m_payload.append(flagMask);
    this->m_payload.append(*((quint8*)(&timeout)+1));
    this->m_payload.append(*(quint8*)&timeout);
    this->m_payload.append(dllsHeader);
    this->m_payload.append((char)SystemAPI::BROADCAST);
    this->m_payload.append(*((quint8*)(&respTimeout)+1));
    this->m_payload.append(*(quint8*)&respTimeout);
    if(respChanList.length() > 8)
    {
        respChanList.truncate(7);
    }
    this->m_payload.append((quint8)respChanList.length());
    this->m_payload.append(respChanList);
    this->m_payload.append(sourcePort);
    this->m_payload.append(destPort);
    this->m_payload.append((char)shellData.length());
    this->m_payload.append(shellData);
}

/*
void MPipe_Agaidi_SendDataMessage::setSessionData(quint8 channel, quint8 subnet, quint8 subnetMask,
                                             quint8 flags, quint8 flagMask, quint16 timeout)
{
    this->m_payload[0] = channel;
    this->m_payload[1] = subnet;
    this->m_payload[2] = subnetMask;
    this->m_payload[3] = flags;
    this->m_payload[4] = flagMask;
    this->m_payload[5] = *((quint8*)(&timeout)+1);
    this->m_payload[6] = *(quint8*)&timeout;
}

/// Unicast - VID
bool MPipe_Agaidi_SendDataMessage::setVID(quint16 id)
{
    if((SystemAPI::Addressing)this->m_payload.data()[7] == SystemAPI::UNICAST)
    {
        this->m_payload[] = 2);   /// ID Length
        this->m_payload[] = *((quint8*)(&id)+1));
        this->m_payload[] = *(quint8*)&id);
        return true;
    }
    else return false;
}

/// Unicast - UID
bool MPipe_Agaidi_SendDataMessage::setUID(quint64 id)
{
    if((SystemAPI::Addressing)this->m_payload.data()[7] == SystemAPI::UNICAST)
    {
        this->m_payload1.truncate(1); /// Clear message (keep addressing option byte)
        this->m_payload1[] = 8);   /// ID Length
        this->m_payload1[] = *((quint8*)(&id)+7));
        this->m_payload1[] = *((quint8*)(&id)+6));
        this->m_payload1[] = *((quint8*)(&id)+5));
        this->m_payload1[] = *((quint8*)(&id)+4));
        this->m_payload1[] = *((quint8*)(&id)+3));
        this->m_payload1[] = *((quint8*)(&id)+2));
        this->m_payload1[] = *((quint8*)(&id)+1));
        this->m_payload1[] = *(quint8*)&id);
        return true;
    }
    else return false;
}


void MPipe_Agaidi_SendDataMessage::setAddressOption(SystemAPI::Addressing addrOption)
{
    if(this->m_payload1.length() > 0)
    {
        this->m_payload1[0] = (char)addrOption;
    }
    else
    {
        this->m_payload1.append((quint8)addrOption);
    }
}


void MPipe_Agaidi_SendDataMessage::setDialogData(quint16 respTimeout, QByteArray respChanList)
{
    this->m_payload2.clear();
    this->m_payload2[] = *((quint8*)(&respTimeout)+1));
    this->m_payload2[] = *(quint8*)&respTimeout);
    if(respChanList.length() > 8)
    {
        respChanList.truncate(7);
    }
    this->m_payload2[] = (quint8)respChanList.length());
    this->m_payload2[] = respChanList);
}

void MPipe_Agaidi_SendDataMessage::setShellData(quint8 sourcePort, quint8 destPort, QByteArray shellData)
{
    this->m_payload3.clear();
    this->m_payload3[] = sourcePort);
    this->m_payload3[] = destPort);
    this->m_payload3[] = (char)shellData.length());
    this->m_payload3[] = shellData);
}
*/
/*
quint16 MPipe_Agaidi_SendDataMessage::calculateCrc()
{
    QByteArray temp = this->toByteArray();
    this->m_crc = CRC16::CRC16_BlockChecksum(temp.left(temp.length() - 2), temp.length() - 2);    /// Remove the crc bytes from the calculation
    return this->m_crc;
}
bool MPipe_Agaidi_SendDataMessage::checkCrc() const
{
    QByteArray temp = this->toByteArray();
    quint16 tempCRC;
    tempCRC = CRC16::CRC16_BlockChecksum(temp.left(temp.length() - 2), temp.length() - 2);    /// Remove the crc bytes from the calculation
    if(this->crc() == tempCRC) return true;
    else return false;
}

QByteArray MPipe_Agaidi_SendDataMessage::toByteArray() const
{
    QByteArray temp;
    temp.append((char)this->m_flags);
    temp.append((char)0); /// Type length
    temp.append((char)(m_payload.length() + m_payload1.length() + m_payload2.length() + m_payload3.length()));
    temp.append((char)2); /// ID length
    temp.append((char)this->m_dirID);
    temp.append((char)this->m_dirCMD);

    temp.append(this->m_payload);
    temp.append(this->m_payload1);
    temp.append(this->m_payload2);
    temp.append(this->m_payload3);

    temp.append(*((quint8*)(&m_seqNum)+1));
    temp.append(*(quint8*)&m_seqNum);

    temp.append(*((quint8*)(&m_crc)+1));
    temp.append(*(quint8*)&m_crc);

    return temp;
}

quint16 MPipe_Agaidi_SendDataMessage::length() const
{
    /// 6 == header length, 4 == footer length
    return 6 + m_payload.length() + m_payload1.length() + m_payload2.length() + m_payload3.length() + 4;
}*/

QueryAPI::CommandType MPipe_Agaidi_TXDone::commandType() const
{
    /// Mask out the other bits
    return (QueryAPI::CommandType)(0x70 & m_payload.data()[0]);
}

QueryAPI::Opcode MPipe_Agaidi_TXDone::opCode() const
{
    /// Mask out the other bits
    return (QueryAPI::Opcode)(0x0F & m_payload.data()[0]);
}

quint8 MPipe_Agaidi_TXDone::commandData() const
{
    return (quint8)m_payload.data()[1];
}



quint8 MPipe_Agaidi_LogISFFile::isfId() const
{
    return (quint8)m_payload.data()[0];
}

quint8 MPipe_Agaidi_LogISFFile::offset() const
{
    return (quint8)m_payload.data()[1];
}

QByteArray MPipe_Agaidi_LogISFFile::fileData() const
{
    return m_payload.right(m_payload.length() - 2);
}



quint16 MPipe_Agaidi_ATTRequest::timeToATT()
{
    return qFromBigEndian<quint16>((uchar*)m_payload.data());
}




MPipe_Agaidi_ShellDataToSRAMSlot::MPipe_Agaidi_ShellDataToSRAMSlot(bool respond) : ALPMessage(ALP::DirID_Agaidi, ALP::DirCMD_ShellDataToSRAM, respond)
{
}

void MPipe_Agaidi_ShellDataToSRAMSlot::setShellData(quint8 slot, quint8 sourcePort, quint8 destPort, const QByteArray &data)
{
    this->m_payload.clear();
    this->m_payload.append(slot);
    this->m_payload.append((char)data.length());
    this->m_payload.append(sourcePort);
    this->m_payload.append(destPort);
    this->m_payload.append(data);
}

MPipe_Agaidi_ApplicationCommand::MPipe_Agaidi_ApplicationCommand(MPipe_Agaidi_ApplicationCommand::ApplicationCommand appCommand, bool respond)
    : ALPMessage(ALP::DirID_Agaidi, ALP::DirCMD_ApplicationCommand, respond)
{
    /// m_payload should be empty at this point(Do a check?)
    m_payload.append((quint8)appCommand);
}


MPipe_Agaidi_ApplicationCommand::ApplicationCommand MPipe_Agaidi_ApplicationCommand::applicationCommand() const
{
    if(m_payload.isEmpty())
    {
        return ErroneousAppCommand;
    }
    else
    {
        return (ApplicationCommand)m_payload[0];
    }
}


MPipe_Agaidi_StartB2BRssiMeasurement::MPipe_Agaidi_StartB2BRssiMeasurement(quint16 b2bTime, quint16 b2aTime, quint8 transmissions, quint8 b2bChannel, quint8 b2aChannel, bool respond)
    : MPipe_Agaidi_ApplicationCommand(MPipe_Agaidi_ApplicationCommand::StartRSSIMeasurementAppCommand, respond)
{
    this->m_payload.append(*((quint8*)(&b2bTime)+1));
    this->m_payload.append(*(quint8*)&b2bTime);
    this->m_payload.append(*((quint8*)(&b2aTime)+1));
    this->m_payload.append(*(quint8*)&b2aTime);
    this->m_payload.append(transmissions);
    this->m_payload.append(b2bChannel);
    this->m_payload.append(b2aChannel);
}

int MPipe_Agaidi_StartB2BRssiMeasurement::b2bTime()
{
    if(m_payload.length() >= 8)
    {
        return qFromBigEndian<quint16>((uchar*)(m_payload.data()+1));
    }
    else return -1;
}

int MPipe_Agaidi_StartB2BRssiMeasurement::b2aTime()
{
    if(m_payload.length() >= 8)
    {
        return qFromBigEndian<quint16>((uchar*)(m_payload.data()+3));
    }
    else return -1;
}

int MPipe_Agaidi_StartB2BRssiMeasurement::transmissions()
{
    if(m_payload.length() >= 8)
    {
        return m_payload.data()[5];
    }
    else return -1;
}

int MPipe_Agaidi_StartB2BRssiMeasurement::b2bChannel()
{
    if(m_payload.length() >= 8)
    {
        return m_payload.data()[6];
    }
    else return -1;
}

int MPipe_Agaidi_StartB2BRssiMeasurement::b2aChannel()
{
    if(m_payload.length() >= 8)
    {
        return m_payload.data()[7];
    }
    else return -1;
}
