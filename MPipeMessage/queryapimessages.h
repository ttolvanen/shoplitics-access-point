#ifndef QUERYAPIMESSAGES_H
#define QUERYAPIMESSAGES_H

#include "mpipemessage.h"

namespace QueryAPI
{
    enum CommandType
    {
        CmdType_Response                = 0x00,
        CmdType_ErrorResponse           = 0x10,
        CmdType_NA2PRequest             = 0x20,
        CmdType_A2PInitialRequest       = 0x40,
        CmdType_A2PIntermediateRequest  = 0x50,
        CmdType_A2PFinalRequest         = 0x70
    };

    enum Opcode
    {
        Opcode_AoF                      = 0x00,
        Opcode_AoFS                     = 0x01,
        Opcode_InvFromFile              = 0x02,
        Opcode_InvFromFileSeries        = 0x03,
        Opcode_FileFileCollection       = 0x04,
        Opcode_SeriesFileCollection     = 0x05,
        Opcode_FileSeriesCollection     = 0x06,
        Opcode_SeriesSeriesCollection   = 0x07,
        Opcode_RequestDatastream        = 0x08,
        Opcode_ProposeDatastream        = 0x09,
        Opcode_AckDatastream            = 0x0A,
        Opcode_ApplicationShell         = 0x0F
    };

    enum ComparisonType
    {
        CompType_NonNull                = 0x00,
        CompType_Arithmetic             = 0x20,
        CompType_StrTokSearch           = 0x40,
        CompType_Custom                 = 0x60
    };

    enum ComparisonParameters
    {
        /// @todo: might have to change this because of the string token search
        CompParam_Inequal               = 0,
        CompParam_Equal                 = 1,
        CompParam_LessThan              = 2,
        CompParam_LessThanOrEqual       = 3,
        CompParam_GreaterThan           = 4,
        CompParam_GreaterThanOrEqual    = 5,

        /// Used when comparison type != Arithmetic
        CompParam_Other
    };

    enum ErrorCode
    {
        Error_InvalidCommandCode                = 0x01,
        Error_invalidCommandParam               = 0x02,
        Error_AuthFail                          = 0x08,
        Error_GenericEncapsulatedProtocolError  = 0x50,
        Error_VIDUnavailable                    = 0x51,

        Error_Unknown
    };

    enum CAType
    {
        CAType_RIGD       = 0x00,
        CAType_RAIND      = 0x08,
        CAType_AIND       = 0x10,
        CAType_DLLDefault = 0x38
    };
}


/// Put command template message
class MPipe_Query_PutCommand : public ALPMessage
{
public:
    MPipe_Query_PutCommand(bool respond);

    void setCommandData(QueryAPI::CommandType cmdType, QueryAPI::Opcode cmdOpcode);
    void setCommandData(QueryAPI::CommandType cmdType, QueryAPI::Opcode cmdOpcode, QueryAPI::CAType catype, bool noCSMA, bool noRadioResponse);
    bool getCommandData(QueryAPI::CommandType& cmdType, QueryAPI::Opcode& cmdOpcode, quint8& cmdExt);

protected:
    MPipe_Query_PutCommand();
};

/// Put dialog template message
class MPipe_Query_PutDialog : public ALPMessage
{
public:
    MPipe_Query_PutDialog(bool respond);

    void setDialogData(quint16 respTimeout, QByteArray respChanList);
    bool getDialogData(quint16& respTimeout, QByteArray& respChanList);

protected:
    MPipe_Query_PutDialog();
};

/// Put query template message
class MPipe_Query_PutQuery : public ALPMessage
{
public:
    MPipe_Query_PutQuery(bool respond);

    /** Mask bit enabled
      * @note If the arrays are longer that 16 bytes they are truncated
      * @note If the compMask & compValue arrays are not the same length payload data is unchanged in the message object
      */
    void setQueryData(QueryAPI::ComparisonType compType, QueryAPI::ComparisonParameters compParam,
                           QByteArray compMask, QByteArray compValue);
    /** Mask bit disabled
      * @note If the array is longer that 16 bytes it is truncated
      */
    void setQueryData(QueryAPI::ComparisonType compType, QueryAPI::ComparisonParameters compParam, QByteArray compValue);

    /// When (masked == false) compMask is empty
    bool getQueryData(bool& masked, QueryAPI::ComparisonType& compType, QueryAPI::ComparisonParameters& compParam,
                        QByteArray& compMask, QByteArray& compValue);
protected:
    MPipe_Query_PutQuery();
};

/// Put ACK template message
class MPipe_Query_PutACK : public ALPMessage
{
public:
    MPipe_Query_PutACK(bool respond, bool VIDUsed);

    /** Appends a new device ID to the message
      * @note If the device ID is not of correct length payload data is unchanged
      */
    void appendACKData(QByteArray deviceID);

    /** Removes a device from the message
      * @note If message is empty, an empty deviceID parameter is cleared
      */
    bool popACKData(QByteArray& deviceID);

protected:
    MPipe_Query_PutACK();

private:
//    bool _VIDUsed;
};

/// Put Error template message
class MPipe_Query_PutError : public ALPMessage
{
public:
    MPipe_Query_PutError(bool respond);

    void setErrorData(QueryAPI::ErrorCode errorCode, quint8 subCode, QByteArray errorData/*, QByteArray extErrorData*/);
    bool getErrorData(QueryAPI::ErrorCode& errorCode, quint8& subCode, QByteArray& errorData/*, QByteArray& extErrorData*/);

protected:
    MPipe_Query_PutError();
};

/// Put ISF compare template message
class MPipe_Query_PutISFComp : public ALPMessage
{
public:
    MPipe_Query_PutISFComp(bool respond);

    void setCompareData(bool series, quint8 id, quint16 offset);
    bool getCompareData(bool& series, quint8& id, quint16& offset);

protected:
    MPipe_Query_PutISFComp();
};

/// Put ISF call template message
class MPipe_Query_PutISFCall : public ALPMessage
{
public:
    MPipe_Query_PutISFCall(bool respond);

    void setCallData(bool series, quint8 id, quint16 maxReturn, quint16 offset);
    bool getCallData(bool& series, quint8& id, quint16& maxReturn, quint16& offset);

protected:
    MPipe_Query_PutISFCall();
};

/// Put ISF file return template message
/// @note Unnecessary? Put ISF return C API function is not used for return messages through the mpipe,
/// instead it is used to put isf data to radio tx queue
class MPipe_Query_ISFFileReturn : public ALPMessage
{
public:
//    MPipe_Query_PutISFFileReturn(bool respond);
//    void setPayloadData();
    bool getFileReturnData(quint8& fileID, quint8& offset, /*quint8& length,*/ QByteArray& data);

protected:
    MPipe_Query_ISFFileReturn();
};

/// Put ISF file series return template message
/// @note Unnecessary? Put ISF return C API function is not used for return messages through the mpipe,
/// instead it is used to put isf data to radio tx queue
class MPipe_Query_ISFSeriesReturn : public ALPMessage
{
public:
//    MPipe_Query_PutISFSeriesReturn(bool respond);
//    void setPayloadData();
    bool getSeriesReturnData(quint8& seriesID, /*quint8& seriesLength,*/ quint16& offset, /*quint16& contentLength,*/
                    QByteArray& seriesData , QByteArray& contentData);

protected:
    MPipe_Query_ISFSeriesReturn();
};

/// Put Request datastream template message
/// @note These datastream messages are a freaking mystery. The specs are horribly nondescriptive and basically nothing is implemented in the OpenTag code.
/// @todo Everything!
/*
class Mpipe_Query_PutReqDs : public ALPMessage
{
public:
    Mpipe_Query_PutReqDs(bool respond);

    /// Payload without ALP message
    void setPayloadData(QByteArray streamData);

    /// Payload with ALP message
    void setPayloadData(QByteArray streamData, QByteArray alpMsg);

    bool getPayloadData(QByteArray& streamData, QByteArray& alpMsg);

protected:
    Mpipe_Query_PutReqDs();
};
*/

/// Put Propose datastream template message
class MPipe_Query_PutPropDs : public ALPMessage
{
public:
    MPipe_Query_PutPropDs(bool respond);

    /// Payload without ALP message
    void setPropDsData(QByteArray streamData);

    /// Payload with ALP message
    void setPropDsData(QByteArray streamData, QByteArray alpMsg);

    bool getPropDsData(QByteArray& streamData, QByteArray& alpMsg);

protected:
    MPipe_Query_PutPropDs();
};


/// Put shell template message
class MPipe_Query_PutShell : public ALPMessage
{
public:
    MPipe_Query_PutShell(bool respond);

    void setShellData(quint8 sourcePort, quint8 destPort, QByteArray shellData);
    bool getShellData(quint8& sourcePort, quint8& destPort, QByteArray& shellData);

protected:
    MPipe_Query_PutShell();
};


/// Query response message
/// Used for all responses to query API messages
class MPipe_Query_Response : public ALPMessage
{
public:
    quint8  status() const;
    quint16 getTXQLength() const;
private:
    MPipe_Query_Response();
};

#endif // QUERYAPIMESSAGES_H
