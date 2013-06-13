#ifndef MPIPEMESSAGE_H
#define MPIPEMESSAGE_H

#include <QByteArray>
#include <QtEndian>
#include <QMetaType>
#ifdef Q_OS_UNIX
//#include <QtDBus>
//#include <QtDBus/QDBusArgument>
#endif
#include "crc16.h"

/// @todo: Look into making most of the functions in these classes inline
/// @todo: Make an enum for the ISF file ids
/**
  *Directive ID's and commands
  */
namespace ALP
{
    enum DirectiveID
    {
        DirID_Null                      = 0x00,
        DirID_FileSystem                = 0x01,
        DirID_Sensor                    = 0x02,
        DirID_DASHForth                 = 0x03,
        DirID_Logger                    = 0x04,
        DirID_security1                 = 0x10,
        DirID_security2                 = 0x11,
        DirID_security3                 = 0x12,
        DirID_security4                 = 0x13,
        DirID_Session                   = 0x80,
        DirID_System                    = 0x81,
        DirID_Query                     = 0x82,
        DirID_Response                  = 0x83,
        DirID_Agaidi                    = 0x84
    };

    /// @todo Do we need to have these commands as an enum? In some cases the command contains more info then the called function.
    enum DirectiveCMD
    {
        /// NULL/ACK
        DirCMD_ACK                      = 0x00,
        DirCMD_NACK                     = 0x7F,

        /// File System commands
        DirCMD_ReadFilePerms            = 0x00,
        DirCMD_ReturnFilePerms          = 0x01,
        DirCMD_WriteFilePerms           = 0x03,
        DirCMD_ReadFileData             = 0x04,
        DirCMD_ReturnFileData           = 0x05,
        DirCMD_WriteFileData            = 0x07,
        DirCMD_ReadFileHeader           = 0x08,
        DirCMD_ReturnFileHeader         = 0x09,
        DirCMD_DeleteFile               = 0x0A,
        DirCMD_CreateFile               = 0x0B,
        DirCMD_ReadFileHeaderAndData    = 0x0C,
        DirCMD_ReturnFileHeaderAndData  = 0x0D,
        DirCMD_RestoreFile              = 0x0E,
        DirCMD_FileError                = 0x0F,

        /// Logger commands
        DirCMD_LogApEvent               = 0x04,
        DirCMD_LogTagEvent              = 0x05,

        /// Session commands
        DirCMD_getnum                   = 0x01,
        DirCMD_flush                    = 0x02,
        DirCMD_isblocked                = 0x03,

        /// System commands
        DirCMD_Sysinit                  = 0x01,
        DirCMD_NewSession               = 0x02,
        DirCMD_OpenRequest              = 0x03,
        DirCMD_CloseRequest             = 0x04,
        DirCMD_StartFlood               = 0x05,
        DirCMD_StartDialog              = 0x06,

        /// Query commands
        DirCMD_PutCmd                   = 0x01,
        DirCMD_PutDialog                = 0x02,
        DirCMD_PutQuery                 = 0x03,
        DirCMD_PutAck                   = 0x04,
        DirCMD_PutError                 = 0x05,
        DirCMD_PutIsfComp               = 0x06,
        DirCMD_PutIsfCall               = 0x07,
        DirCMD_PutIsfReturn             = 0x08,
        DirCMD_PutReqds                 = 0x09,
        DirCMD_PutPropDs                = 0x0A,
        DirCMD_PutShell                 = 0x0B,

        DirCMD_PutIsfSeriesReturn       = 0x48,

        /// Radio response commands
        DirCMD_ISFQueryResponse         = 0x01,
        DirCMD_DatastreamResponse       = 0x02,
        DirCMD_UnknownResponse          = 0x03,
        DirCMD_ACKResponse              = 0x04,
        DirCMD_InventoryResponse        = 0x05,
        DirCMD_ShellCommandResponse     = 0x06,
        DirCMD_AnnouncementOfFile       = 0x07,

        /// Agaidi API commands
        DirCMD_SendData                 = 0x01,
        DirCMD_TXDone                   = 0x02,
        DirCMD_LogISF                   = 0x03,
        DirCMD_ATTRequest               = 0x04,
        DirCMD_ShellDataToSRAM          = 0x05,
        DirCMD_SettingInit              = 0x06,
        DirCMD_BeaconConnected          = 0x07,
        DirCMD_ApplicationCommand       = 0x08
    };

    enum TypeNameFormat
    {
        TNF_UNKNOWN                     = 0x05,
        TNF_UNCHANGED                   = 0x06
    };

    enum FileBlock
    {
        GFB                             = 0x10,
        ISFSB                           = 0x20,
        ISFB                            = 0x30
    };

    enum FileError
    {
        FileError_NoError               = 0x00,
        FileError_IdDoesntExist         = 0x01,
        FileError_IdAlreadyExists       = 0x02,
        FileError_FileUnrestoreable     = 0x03,
        FileError_NoPermission          = 0x04,
        FileError_LengthBeyondLimit     = 0x05,
        FileError_AllocBeyondLimit      = 0x06,
        FileError_OffsetOutOfBounds     = 0x07,
        FileError_DataOutOfBounds       = 0x08,
        FileError_Unknown               = 0xFF
    };
}

/// Generic base class for all MPipe ALP messages.
class MPipeMessage
{
public:
    MPipeMessage(){} /// QMetaType requires this to be public
    MPipeMessage(const quint8 flags, const ALP::DirectiveID, const ALP::DirectiveCMD,
                 const bool respond, const QByteArray payload);
    MPipeMessage(const quint8 flags, const ALP::DirectiveID, const ALP::DirectiveCMD, const bool respond);

    /** Constructs an MPipe message from a QByteArray
      * @warning Returns without parsing the message if the length of the message is incorrect.
      */
    MPipeMessage(const QByteArray&);
    /** Serializes the class to a QByteArray
      */
    QByteArray toByteArray() const;

    /// Methods for getting & setting the flags
    bool isMessageBegin() const;
    void setMessageBegin(const bool);

    bool isMessageEnd() const;
    void setMessageEnd(const bool);

    bool isChunked() const;
    void setChunked(const bool);

    /* MPipe messages are always short records (?)
    bool isShortRecord() const;
    void setShortRecord(const bool);
    */

    /* ID length is always present in MPipe messages (?)
    bool isIDLengthSet() const;
    void setIDLength(const bool);
    */

    ALP::TypeNameFormat TNF() const;
    void setTNF(const ALP::TypeNameFormat);



    ALP::DirectiveID directiveId() const ;

    /** Overwrites the directive ID
      */
    void setDirectiveID(ALP::DirectiveID id);

    /** @return Message's Directive CMD. Does not contain the respond bit!
      * @see MPipeMessage::respondState() if you want to get the respond bit state
      */
    ALP::DirectiveCMD directiveCmd() const ;
    /** Overwrites the directive CMD
      * @note Does not modify the respond bit.
      * @see MPipeMessage::setRespondState(bool) if you want to change the respond bit state
      */
    void setDirectiveCMD(ALP::DirectiveCMD cmd);

    bool respondState() const ;
    void setRespondState(bool state);

    quint16 sequenceNumber() const ;
    void setSequenceNumber(quint16 m_seqNum);

    /// Returns the crc value stored in the member variable
    quint16 crc() const ;
    /// Calculates the crc of the message, stores it in the member variable and also returns it
    quint16 calculateCrc();
    /// Calculates the crc of the message and compares it to the crc value stored in the member variable
    bool checkCrc() const ;

    QByteArray payload() const ;
    void setPayload(QByteArray payload);
    void clearPayload();

    void appendPayloadData(quint8);
    bool popPayloadData(quint8&);

    quint16 length() const;

    /// Registers the MPipeMessage class with the Qt type system
    static void registerMetaType();

#ifdef Q_OS_UNIX
//    friend QDBusArgument &operator<<(QDBusArgument &argument, const MPipeMessage &message);
//    friend const QDBusArgument &operator>>(const QDBusArgument &argument, MPipeMessage &message);
#endif

protected:
//    MPipeMessage(){}
    quint8              m_flags;
    //quint8              typeLength;    //Always zero
    //quint8              _payloadLength;
    //quint8              idLength;    //Always two(?)
    ALP::DirectiveID    m_dirID;
    ALP::DirectiveCMD   m_dirCMD;
//    bool                _respond;
    /** @note These two should probably be handled separately in the mpipe class.
      * Because ALP messages embedded in datastream messages should probably not contain these at all **/
    quint16             m_seqNum;
    quint16             m_crc;

    /// @todo: add a mutex for this payload(?)
    QByteArray          m_payload;
};


Q_DECLARE_METATYPE(MPipeMessage)

/// Non instanceable convenience class that disables direct manipulation of the directive ID & CMD & payload
/// @todo unnecessary?
class ALPMessage : public MPipeMessage
{
protected:
    ALPMessage(const ALP::DirectiveID dirID, const ALP::DirectiveCMD dirCMD, const bool respond);
    ALPMessage(){}
    QByteArray payload() const ;
    //void appendPayloadData(quint8);
    void setPayload(QByteArray payload);
    void setDirectiveID(ALP::DirectiveID id);
    void setDirectiveCMD(ALP::DirectiveCMD cmd);
};

/**
  * Classes that represent the different DASH7 & OpenTag ALP messages
  */

/// ACK Message. Directive ID: 0x00, CMD: 0x00 | 0x7F
class MPipe_ACK : public ALPMessage
{
public:
    MPipe_ACK(bool ack);
    MPipe_ACK(const QByteArray&);

    bool ackState() const ;
    void setACKState(const bool state);

private:
    MPipe_ACK();
};



#endif // MPIPEMESSAGE_H
