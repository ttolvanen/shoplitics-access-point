#include "queryapimessages.h"

/*************************************************************************
  * Query API - Put command template
  ************************************************************************/
MPipe_Query_PutCommand::MPipe_Query_PutCommand(bool respond)
    : ALPMessage(ALP::DirID_Query, ALP::DirCMD_PutCmd, respond)
{
//    MPipeMessage::setDirectiveID(ALP::DirID_Query);
//    MPipeMessage::setDirectiveCMD(ALP::DirCMD_PutCmd);
//    this->setRespondState(respond);
//    this->_flags = 0x18;        /// Short record & ID length field bit are always on
//    this->setMessageBegin(true);
//    this->setMessageEnd(true);
//    this->setTNF(ALP::TNF_UNKNOWN);
}

void MPipe_Query_PutCommand::setCommandData(QueryAPI::CommandType cmdType, QueryAPI::Opcode cmdOpcode)
{
    this->m_payload.clear();
//    this->_payload.data()[0] = (quint8)(cmdType << 4) + (quint8)cmdOpcode;
//    if(cmdExt) this->_payload.data()[0] |= 0x80;
    this->m_payload.append(cmdType);
    this->m_payload.append(cmdOpcode);
//    if(cmdExt) this->m_payload.append((char)1);
    /*else*/       this->m_payload.append((char)0); /// No cmd extension
}

void MPipe_Query_PutCommand::setCommandData(QueryAPI::CommandType cmdType, QueryAPI::Opcode cmdOpcode, QueryAPI::CAType catype, bool noCSMA, bool noRadioResponse)
{
    this->m_payload.clear();
//    this->_payload.data()[0] = (quint8)(cmdType << 4) + (quint8)cmdOpcode;
//    if(cmdExt) this->_payload.data()[0] |= 0x80;
    this->m_payload.append(cmdType);
    this->m_payload.append(cmdOpcode);
    quint8 temp = (quint8)catype;
    if(noCSMA)     temp |= 0x04;
    if(noRadioResponse) temp |= 0x02;
    this->m_payload.append(temp);
}

bool MPipe_Query_PutCommand::getCommandData(QueryAPI::CommandType& cmdType, QueryAPI::Opcode& cmdOpcode, quint8& cmdExt)
{
    if(this->m_payload.length() == 3)
    {
        cmdType   = (QueryAPI::CommandType)this->m_payload.data()[0];
        cmdOpcode = (QueryAPI::Opcode)this->m_payload.data()[1];
        cmdExt    = (quint8)this->m_payload.data()[2];
        return true;
    }
    else
    {
        cmdType   = QueryAPI::CmdType_Response;
        cmdOpcode = QueryAPI::Opcode_AoF;
        cmdExt    = 0;
        return false;
    }
}

/*************************************************************************
  * Query API - Put dialog template
  ************************************************************************/
MPipe_Query_PutDialog::MPipe_Query_PutDialog(bool respond)
    : ALPMessage(ALP::DirID_Query, ALP::DirCMD_PutDialog, respond)
{
//    MPipeMessage::setDirectiveID(ALP::DirID_Query);
//    MPipeMessage::setDirectiveCMD(ALP::DirCMD_PutDialog);
//    this->setRespondState(respond);
//    this->_flags = 0x18;        /// Short record & ID length field bit are always on
//    this->setMessageBegin(true);
//    this->setMessageEnd(true);
//    this->setTNF(ALP::TNF_UNKNOWN);
}

void MPipe_Query_PutDialog::setDialogData(quint16 respTimeout, QByteArray respChanList)
{
    this->m_payload.clear();
    this->m_payload.append(*((quint8*)(&respTimeout)+1));
    this->m_payload.append(*(quint8*)&respTimeout);
    if(respChanList.length() > 8)
    {
        respChanList.truncate(7);
    }
    this->m_payload.append((quint8)respChanList.length());
    this->m_payload.append(respChanList);
}

bool MPipe_Query_PutDialog::getDialogData(quint16& respTimeout, QByteArray& respChanList)
{
    if(this->m_payload.length() >= 3)
    {
        respTimeout = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[0]);
        quint8 tempLength = this->m_payload[2];
        if(tempLength > 0)
        {
            respChanList = this->m_payload.right(tempLength);
        }
        else
        {
            respChanList.clear();
        }
        return true;
    }
    else
    {
        respTimeout = 0;
        respChanList.clear();
        return false;
    }
}

/*************************************************************************
  * Query API - Put query template
  ************************************************************************/
MPipe_Query_PutQuery::MPipe_Query_PutQuery(bool respond)
    : ALPMessage(ALP::DirID_Query, ALP::DirCMD_PutQuery, respond)
{
//    MPipeMessage::setDirectiveID(ALP::DirID_Query);
//    MPipeMessage::setDirectiveCMD(ALP::DirCMD_PutQuery);
//    this->setRespondState(respond);
//    this->_flags = 0x18;        /// Short record & ID length field bit are always on
//    this->setMessageBegin(true);
//    this->setMessageEnd(true);
//    this->setTNF(ALP::TNF_UNKNOWN);
}

void MPipe_Query_PutQuery::setQueryData(QueryAPI::ComparisonType compType, QueryAPI::ComparisonParameters compParam,
                       QByteArray compMask, QByteArray compValue)
{
    if(compMask.length() == compValue.length())
    {
        this->m_payload.clear();
        this->m_payload.append(0x80 + (quint8)compType + (quint8)compParam);
        /// Truncate arrays if they are too long
        if(compValue.length() > 16)
        {
            compValue.truncate(16);
            compMask.truncate(16);
        }
        this->m_payload.append((quint8)compValue.length());
        this->m_payload.append(compMask);
        this->m_payload.append(compValue);
    }
}

void MPipe_Query_PutQuery::setQueryData(QueryAPI::ComparisonType compType, QueryAPI::ComparisonParameters compParam, QByteArray compValue)
{
    this->m_payload.clear();
    this->m_payload.append((quint8)compType + (quint8)compParam);
    /// Truncate arrays if they are too long
    if(compValue.length() > 16)
    {
        compValue.truncate(16);
    }
    this->m_payload.append((quint8)compValue.length());
    this->m_payload.append(compValue);
}

bool MPipe_Query_PutQuery::getQueryData(bool& masked, QueryAPI::ComparisonType& compType, QueryAPI::ComparisonParameters& compParam,
                    QByteArray& compMask, QByteArray& compValue)
{
    if(this->m_payload.length() >= 2)
    {
        quint8 temp = this->m_payload.data()[0];
        if(temp & 0x80) masked = true;
        else            masked = false;
        compType  = (QueryAPI::ComparisonType)(temp & 0x60);
        compParam = (QueryAPI::ComparisonParameters)(temp & 0x1F);

        temp = this->m_payload.data()[1];
        if(masked) compMask = this->m_payload.mid(2, temp);
        else       compMask.clear();

        compValue = this->m_payload.right(temp);
        return true;
    }
    else
    {
        masked    = false;
        compType  = QueryAPI::CompType_Custom;
        compParam = QueryAPI::CompParam_Other;
        compMask.clear();
        compValue.clear();
        return false;
    }
}

/*************************************************************************
  * Query API - Put ACK template
  ************************************************************************/
MPipe_Query_PutACK::MPipe_Query_PutACK(bool respond, bool VIDUsed)
    : ALPMessage(ALP::DirID_Query, ALP::DirCMD_PutAck, respond)
{
//    MPipeMessage::setDirectiveID(ALP::DirID_Query);
//    MPipeMessage::setDirectiveCMD(ALP::DirCMD_PutAck);
//    this->setRespondState(respond);
//    this->_flags = 0x18;        /// Short record & ID length field bit are always on
//    this->setMessageBegin(true);
//    this->setMessageEnd(true);
//    this->setTNF(ALP::TNF_UNKNOWN);
//    this->_VIDUsed = VIDUsed;
    this->m_payload.append((char)0);         /// Number of ACKs
    if(VIDUsed)  this->m_payload.append(2);  /// VID length
    else         this->m_payload.append(8);  /// UID length
}

void MPipe_Query_PutACK::appendACKData(QByteArray deviceID)
{
    /// Check if the id is of a proper length
    if(deviceID.length() == this->m_payload.data()[1])
    {
        this->m_payload.append(deviceID);
        this->m_payload.data()[0]++;
    }
}

bool MPipe_Query_PutACK::popACKData(QByteArray& deviceID)
{
    if(this->m_payload.data()[0] > 0)   /// Check if there are any device IDs in the payload
    {
        quint8 idLength = this->m_payload[1];
        /// Check the length of the device ID (2 or 8 bytes)
//        if(this->_VIDUsed) idLength = 2;
//        else               idLength = 8;

        if(this->m_payload.length() >= idLength + 1)    /// Check if there actually is enough data in the payload
        {
            deviceID = this->m_payload.right(idLength);
            this->m_payload.truncate(this->m_payload.length() - idLength);
        }
        else
        {
            deviceID.clear();
            return false;
        }
        this->m_payload.data()[0]--;
        return true;
    }
    else
    {
        deviceID.clear();
        return false;
    }
}


/*************************************************************************
  * Query API - Put error template
  ************************************************************************/
MPipe_Query_PutError::MPipe_Query_PutError(bool respond)
    : ALPMessage(ALP::DirID_Query, ALP::DirCMD_PutError, respond)
{
//    MPipeMessage::setDirectiveID(ALP::DirID_Query);
//    MPipeMessage::setDirectiveCMD(ALP::DirCMD_PutError);
//    this->setRespondState(respond);
//    this->_flags = 0x18;        /// Short record & ID length field bit are always on
//    this->setMessageBegin(true);
//    this->setMessageEnd(true);
//    this->setTNF(ALP::TNF_UNKNOWN);
}

void MPipe_Query_PutError::setErrorData(QueryAPI::ErrorCode errorCode, quint8 subCode, QByteArray errorData)
{
    this->m_payload.clear();
    this->m_payload.append((quint8)errorCode);
    this->m_payload.append((quint8)subCode);
    this->m_payload.append(errorData);
}

bool MPipe_Query_PutError::getErrorData(QueryAPI::ErrorCode& errorCode, quint8& subCode, QByteArray& errorData)
{
    if(this->m_payload.length() >= 2)
    {
        errorCode = (QueryAPI::ErrorCode)this->m_payload.data()[0];
        subCode   = this->m_payload.data()[1];
        errorData = this->m_payload.right(this->m_payload.length() - 2);
        return true;
    }
    else
    {
        errorCode = QueryAPI::Error_Unknown;
        subCode   = 0;
        errorData.clear();
        return false;
    }
}


/*************************************************************************
  * Query API - Put ISF compare template
  ************************************************************************/
MPipe_Query_PutISFComp::MPipe_Query_PutISFComp(bool respond)
    : ALPMessage(ALP::DirID_Query, ALP::DirCMD_PutIsfComp, respond) {}

void MPipe_Query_PutISFComp::setCompareData(bool series, quint8 id, quint16 offset)
{
    this->m_payload.clear();
    if(series) this->m_payload.append((char)1);
    else       this->m_payload.append((char)0);
    this->m_payload.append(id);
    this->m_payload.append(*((quint8*)(&offset)+1));
    this->m_payload.append(*(quint8*)&offset);
}

bool MPipe_Query_PutISFComp::getCompareData(bool& series, quint8& id, quint16& offset)
{
    if(this->m_payload.length() == 4)
    {
        if(this->m_payload.data()[0] > 0) series = true;
        else                             series = false;
        id     = (quint8)this->m_payload.data()[1];
        offset = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[2]);
        return true;
    }
    else
    {
        series = false;
        id     = 0;
        offset = 0;
        return false;
    }
}


/*************************************************************************
  * Query API - Put ISF call template
  ************************************************************************/
MPipe_Query_PutISFCall::MPipe_Query_PutISFCall(bool respond)
    : ALPMessage(ALP::DirID_Query, ALP::DirCMD_PutIsfCall, respond) {}

void MPipe_Query_PutISFCall::setCallData(bool series, quint8 id, quint16 maxReturn, quint16 offset)
{
    this->m_payload.clear();
    if(series) this->m_payload.append(1);
    else       this->m_payload.append((char)0);
    this->m_payload.append(id);
    this->m_payload.append(*((quint8*)(&maxReturn)+1));
    this->m_payload.append(*(quint8*)&maxReturn);
    this->m_payload.append(*((quint8*)(&offset)+1));
    this->m_payload.append(*(quint8*)&offset);
}

bool MPipe_Query_PutISFCall::getCallData(bool& series, quint8& id, quint16& maxReturn, quint16& offset)
{
    if(this->m_payload.length() == 6)
    {
        if(this->m_payload.data()[0] > 0) series = true;
        else                             series = false;
        id        = (quint8)this->m_payload.data()[1];
        maxReturn = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[2]);
        offset    = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[4]);
        return true;
    }
    else
    {
        series    = false;
        id        = 0;
        maxReturn = 0;
        offset    = 0;
        return false;
    }
}

/*************************************************************************
  * Query API - ISF file return template
  ************************************************************************/
bool MPipe_Query_ISFFileReturn::getFileReturnData(quint8& fileID, quint8& offset, QByteArray& data)
{
    if(this->m_payload.length() >= 3)
    {
        quint8 length;
        fileID = (quint8)this->m_payload.data()[0];
        offset = (quint8)this->m_payload.data()[1];
        length = (quint8)this->m_payload.data()[2];
        data   = this->m_payload.right(length);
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
  * Query API - ISF file series return template
  ************************************************************************/
bool MPipe_Query_ISFSeriesReturn::getSeriesReturnData(quint8& seriesID, /*quint8& seriesLength,*/ quint16& offset, /*quint16& contentLength,*/
                QByteArray& seriesData , QByteArray& contentData)
{
    if(this->m_payload.length() >= 6)
    {
        quint16 length;
        seriesID    = (quint8)this->m_payload.data()[0];
        length      = (quint16)this->m_payload.data()[1];
        offset      = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[2]);
        seriesData  = this->m_payload.mid(6, length);
        length      = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[4]);
        contentData = this->m_payload.right(length);
        return true;
    }
    else
    {
        seriesID      = 0;
//        seriesLength  = 0;
        offset        = 0;
//        contentlength = 0;
        seriesData.clear();
        contentData.clear();
        return false;
    }
}

/*************************************************************************
  * Query API - Put request datastream template
  ************************************************************************/
/// @todo: Everything!

/*************************************************************************
  * Query API - Put propose datastream template
  ************************************************************************/
MPipe_Query_PutPropDs::MPipe_Query_PutPropDs(bool respond)
    : ALPMessage(ALP::DirID_Query, ALP::DirCMD_PutPropDs, respond)
{
//    MPipeMessage::setDirectiveID(ALP::DirID_Query);
//    MPipeMessage::setDirectiveCMD(ALP::DirCMD_PutPropDs);
//    this->setRespondState(respond);
//    this->_flags = 0x18;        /// Short record & ID length field bit are always on
//    this->setMessageBegin(true);
//    this->setMessageEnd(true);
//    this->setTNF(ALP::TNF_UNKNOWN);
}

/// Payload without ALP message
void MPipe_Query_PutPropDs::setPropDsData(QByteArray streamData)
{
    quint16 temp = streamData.length();
    this->m_payload.append(*((quint8*)(&temp)+1));
    this->m_payload.append(*(quint8*)&temp);
    this->m_payload.append(streamData);
    this->m_payload.append((char)0);
}

/// Payload with ALP message
void MPipe_Query_PutPropDs::setPropDsData(QByteArray streamData, QByteArray alpMsg)
{
    quint16 temp = streamData.length();
    this->m_payload.append(*((quint8*)(&temp)+1));
    this->m_payload.append(*(quint8*)&temp);
    this->m_payload.append(streamData);
    this->m_payload.append((char)1);
    this->m_payload.append(alpMsg);
}

bool MPipe_Query_PutPropDs::getPropDsData(QByteArray& streamData, QByteArray& alpMsg)
{
    if(this->m_payload.length() >= 3)
    {
        quint16 temp = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[0]);
        streamData = this->m_payload.mid(2, temp);
        if(this->m_payload.data()[2 + temp])
        {
            alpMsg = this->m_payload.right(this->m_payload.length() - (2 + temp + 1));
        }
        else
        {
            alpMsg.clear();
        }
        return true;
    }
    else
    {
        streamData.clear();
        alpMsg.clear();
        return false;
    }
}

/*************************************************************************
  * Query API - Put shell template
  ************************************************************************/
MPipe_Query_PutShell::MPipe_Query_PutShell(bool respond) : ALPMessage(ALP::DirID_Query, ALP::DirCMD_PutShell, respond) {}

void MPipe_Query_PutShell::setShellData(quint8 sourcePort, quint8 destPort, QByteArray shellData)
{
    this->m_payload.clear();
    this->m_payload.append(sourcePort);
    this->m_payload.append(destPort);
    this->m_payload.append((char)shellData.length());
    this->m_payload.append(shellData);
}

bool MPipe_Query_PutShell::getShellData(quint8& sourcePort, quint8& destPort, QByteArray& shellData)
{
    if(this->m_payload.length() >= 3)
    {
        quint8 length;
        sourcePort = (quint8)this->m_payload.data()[0];
        destPort   = (quint8)this->m_payload.data()[1];
        length     = (quint8)this->m_payload.data()[2];
        shellData  = this->m_payload.right(length);
        return true;
    }
    else
    {
        sourcePort = 0;
        destPort   = 0;
        shellData.clear();
        return false;
    }
}

/*************************************************************************
  * Query API - Query Response
  ************************************************************************/
quint8 MPipe_Query_Response::status() const
{
    if(this->m_payload.length() > 0)
    {
        return MPipeMessage::payload().data()[0];
    }
    else return 0xFF;
}

quint16 MPipe_Query_Response::getTXQLength() const
{
    if(this->m_payload.length() > 2)
    {
        return qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[1]);
    }
    else return 0xFFFF;
}
