#include "mpipemessage.h"

MPipeMessage::MPipeMessage(const quint8 flags, const ALP::DirectiveID dirID, const ALP::DirectiveCMD dirCMD,
             const bool respond, const QByteArray payload)
{
    this->m_flags = flags;
    this->m_dirID = dirID;
    if(respond) this->m_dirCMD = (ALP::DirectiveCMD)(dirCMD | 0x80);
    else this->m_dirCMD = dirCMD;
    this->m_payload = payload;
}

MPipeMessage::MPipeMessage(const quint8 flags, const ALP::DirectiveID dirID, const ALP::DirectiveCMD dirCMD, const bool respond)
{
    this->m_flags = flags;
    this->m_dirID = dirID;
    if(respond) this->m_dirCMD = (ALP::DirectiveCMD)(dirCMD | 0x80);
    else this->m_dirCMD = dirCMD;
}


MPipeMessage::MPipeMessage(const QByteArray& message)
{
    int payloadLength = (quint8)message.data()[2];

    /// Check if the message is as long as it says it is (payload length + header&footer length). If it's not then return.
    if(message.length() == payloadLength + 10)
    {
        this->m_flags = (quint8)message.data()[0];
        this->m_dirID = (ALP::DirectiveID)((quint8)message.data()[4]);
        this->m_dirCMD = (ALP::DirectiveCMD)((quint8)message.data()[5]);

        this->m_payload = message.mid(6, payloadLength);

        this->m_seqNum = qFromBigEndian<quint16>((uchar*)&message.data()[6+payloadLength]);
        this->m_crc = qFromBigEndian<quint16>((uchar*)message.right(2).data());
    }
    else if(message.length() == payloadLength + 6) /// This is a hack for ALP messages received in an Datastream response that don't contain the footer bytes
    {
        this->m_flags = (quint8)message.data()[0];
        this->m_dirID = (ALP::DirectiveID)((quint8)message.data()[4]);
        this->m_dirCMD = (ALP::DirectiveCMD)((quint8)message.data()[5]);

        this->m_payload = message.mid(6, payloadLength);

        this->m_seqNum = 0;
        this->calculateCrc();
    }
}

QByteArray MPipeMessage::toByteArray() const
{
    QByteArray temp;
    temp.append((char)this->m_flags);
    temp.append((char)0); /// Type length
    temp.append((char)m_payload.length());
    temp.append((char)2); /// ID length
    temp.append((char)this->m_dirID);
    temp.append((char)this->m_dirCMD);

    temp.append(this->m_payload);

    temp.append(*((quint8*)(&m_seqNum)+1));
    temp.append(*(quint8*)&m_seqNum);

    temp.append(*((quint8*)(&m_crc)+1));
    temp.append(*(quint8*)&m_crc);

    return temp;
}

bool MPipeMessage::isMessageBegin() const
{
    return m_flags & 0x80;
}

void MPipeMessage::setMessageBegin(const bool state)
{
    if(state) m_flags |= 0x80;
    else m_flags &= 0x7F;
}

bool MPipeMessage::isMessageEnd() const
{
    return m_flags & 0x40;
}

void MPipeMessage::setMessageEnd(const bool state)
{
    if(state) m_flags |= 0x40;
    else m_flags &= 0xBF;
}

bool MPipeMessage::isChunked() const
{
    return m_flags & 0x20;
}

void MPipeMessage::setChunked(const bool state)
{
    if(state) m_flags |= 0x20;
    else m_flags &= 0xDF;
}

ALP::TypeNameFormat MPipeMessage::TNF() const
{
    return (ALP::TypeNameFormat)(m_flags & 0x07);
}

void MPipeMessage::setTNF(const ALP::TypeNameFormat tnf)
{
    m_flags = (m_flags & 0xF8) | tnf;
}

ALP::DirectiveID MPipeMessage::directiveId() const
{
    return this->m_dirID;
}

void MPipeMessage::setDirectiveID(ALP::DirectiveID id)
{
    this->m_dirID = id;
}


ALP::DirectiveCMD MPipeMessage::directiveCmd() const
{
    return (ALP::DirectiveCMD)(this->m_dirCMD & 0x7F);
}


void MPipeMessage::setDirectiveCMD(ALP::DirectiveCMD cmd)
{
    this->m_dirCMD = ALP::DirectiveCMD((this->m_dirCMD & 0x80) | cmd);
}

bool MPipeMessage::respondState() const
{
    return (bool)(this->m_dirCMD & 0x80);
}

void MPipeMessage::setRespondState(bool state)
{
    if(state) this->m_dirCMD = (ALP::DirectiveCMD)(this->m_dirCMD | 0x80);
    else this->m_dirCMD = (ALP::DirectiveCMD)(this->m_dirCMD & 0x7F);
}

quint16 MPipeMessage::sequenceNumber() const
{
    return this->m_seqNum;
}

void MPipeMessage::setSequenceNumber(quint16 seqNum)
{
    this->m_seqNum = seqNum;
}

quint16 MPipeMessage::crc() const
{
    return this->m_crc;
}

quint16 MPipeMessage::calculateCrc()
{
    QByteArray temp = this->toByteArray();
    this->m_crc = CRC16::CRC16_BlockChecksum(temp.left(temp.length() - 2), temp.length() - 2);    /// Remove the crc bytes from the calculation
    return this->m_crc;
}

bool MPipeMessage::checkCrc() const
{
    QByteArray temp = this->toByteArray();
    quint16 tempCRC;
    tempCRC = CRC16::CRC16_BlockChecksum(temp.left(temp.length() - 2), temp.length() - 2);    /// Remove the crc bytes from the calculation
    if(this->crc() == tempCRC) return true;
    else return false;
}

QByteArray MPipeMessage::payload() const
{
    return this->m_payload;
}

void MPipeMessage::setPayload(QByteArray payload)
{
    this->m_payload = payload;
}

void MPipeMessage::clearPayload()
{
    this->m_payload.clear();
}

void MPipeMessage::appendPayloadData(quint8 byte)
{
    this->m_payload.append((char)byte);
}

bool MPipeMessage::popPayloadData(quint8& byte)
{
    if(this->m_payload.length() > 0)
    {
        byte = (quint8)this->m_payload.data()[this->m_payload.length() - 1];
        this->m_payload.remove(this->m_payload.length() - 1, 1);
        return true;
    }
    else
    {
        byte = 0;
        return false;
    }
}

quint16 MPipeMessage::length() const
{
    /// 6 == header length, 4 == footer length
    return 6 + payload().length() + 4;
}

void MPipeMessage::registerMetaType()
{
    qRegisterMetaType<MPipeMessage>("MPipeMessage");
#ifdef Q_OS_UNIX
//    qDBusRegisterMetaType<MPipeMessage>();
#endif
}

#ifdef Q_OS_UNIX
///// Marshall the MPipeMessage data into a D-Bus argument
//QDBusArgument &operator<<(QDBusArgument &argument, const MPipeMessage &message)
//{
//    argument.beginStructure();
//    argument << message.toByteArray();
//    argument.endStructure();
//    return argument;
//}

//// Retrieve the MPipeMessage data from the D-Bus argument
//const QDBusArgument &operator>>(const QDBusArgument &argument, MPipeMessage &message)
//{
//    QByteArray temp;
//    argument.beginStructure();
//    argument >> temp;
//    argument.endStructure();
//    message = MPipeMessage(temp);
//    return argument;
//}
#endif

/********************************************
  * ALP Message base class
  *******************************************/
ALPMessage::ALPMessage(const ALP::DirectiveID dirID, const ALP::DirectiveCMD dirCMD, const bool respond)
{
    MPipeMessage::setDirectiveID(dirID);
    MPipeMessage::setDirectiveCMD(dirCMD);
    this->setRespondState(respond);
    this->m_flags = 0x18;     /// Short record & ID length field bit are always on
    this->setMessageBegin(true);
    this->setMessageEnd(true);
    this->setTNF(ALP::TNF_UNKNOWN);
}

/********************************************
  * ACK Message
  *******************************************/
/// Set ACK state (ACK or NACK)
MPipe_ACK::MPipe_ACK(bool ack) : ALPMessage(ALP::DirID_Null, (ALP::DirectiveCMD)NULL, false)
{
//    MPipeMessage::setDirectiveID(ALP::DirID_null);
    if(ack) MPipeMessage::setDirectiveCMD(ALP::DirCMD_ACK);
    else    MPipeMessage::setDirectiveCMD(ALP::DirCMD_NACK);
//    this->_flags = 0x18;     /// Short record & ID length field bit are always on
//    this->setMessageBegin(true);
//    this->setMessageEnd(true);
//    this->setTNF(ALP::TNF_UNKNOWN);
}

//MPipe_ACK::MPipe_ACK(const QByteArray& data) : MPipeMessage(data) {}

/// Return ACK state
bool MPipe_ACK::ackState() const
{
    if(this->directiveCmd() == ALP::DirCMD_ACK) return true;
    else return false;
}

void MPipe_ACK::setACKState(const bool state)
{
    if(state) MPipeMessage::setDirectiveCMD(ALP::DirCMD_ACK);
    else      MPipeMessage::setDirectiveCMD(ALP::DirCMD_NACK);
}
