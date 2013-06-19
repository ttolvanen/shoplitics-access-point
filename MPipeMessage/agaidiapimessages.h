#ifndef AGAIDIALPMESSAGES_H
#define AGAIDIALPMESSAGES_H

#include "mpipemessage.h"
#include "systemapimessages.h"
#include "queryapimessages.h"


class MPipe_Agaidi_SendDataMessage : public ALPMessage
{
public:
    MPipe_Agaidi_SendDataMessage(bool respond);

    /// New session data
    void setSessionData(quint8 channel, quint8 subnet, quint8 subnetMask, quint8 flags, quint8 flagMask, quint16 timeout);
//    bool getSessionData(quint8& channel, quint8& subnet, quint8& subnetMask, quint8& flags, quint8& flagMask, quint16& timeout);
/*
    /// Open request data (Only uni- & broadcast implemented atm.)
    /// Unicast - VID
    bool setVID(quint16 id);
    /// Unicast - UID
    bool setUID(quint64 id);
    void setAddressOption(SystemAPI::Addressing);
//    SystemAPI::Addressing getAddressOption();

    /// Dialog template data
    void setDialogData(quint16 respTimeout, QByteArray respChanList);
//    bool getDialogData(quint16& respTimeout, QByteArray& respChanList);

    /// Put shell template data
    void setShellData(quint8 sourcePort, quint8 destPort, QByteArray shellData);
*/
    /// UNICAST, VID,
    void setUnicastData(quint8 channel, quint8 subnet, quint8 subnetMask, quint8 flags, quint8 flagMask, quint16 timeout,
                        QByteArray dllsHeader, quint16 id,
                        quint16 respTimeout, QByteArray respChanList,
                        quint8 sourcePort, quint8 destPort, QByteArray shellData);

    /// UNICAST, UID,
    void setUnicastData(quint8 channel, quint8 subnet, quint8 subnetMask, quint8 flags, quint8 flagMask, quint16 timeout,
                        QByteArray dllsHeader, quint64 id,
                        quint16 respTimeout, QByteArray respChanList,
                        quint8 sourcePort, quint8 destPort, QByteArray shellData);

    void setUnicastData(quint8 channel, quint8 subnet, quint8 subnetMask, quint8 flags, quint8 flagMask, quint16 timeout, QByteArray dllsHeader, QString id,
                        quint16 respTimeout, QByteArray respChanList,
                        quint8 sourcePort, quint8 destPort, QByteArray shellData);

    /// BROADCAST
    void setBroadcastData(quint8 channel, quint8 subnet, quint8 subnetMask, quint8 flags, quint8 flagMask, quint16 timeout, QByteArray dllsHeader,
                          quint16 respTimeout, QByteArray respChanList,
                          quint8 sourcePort, quint8 destPort, QByteArray shellData);

//    bool getShellData(quint8& sourcePort, quint8& destPort, QByteArray& shellData);
/*
    /// A specific serialization method is used because several payload QByteArrays are used
    QByteArray toByteArray() const;

    /// New crc calculation methods must also be used for previously mentioned reason (I think?)
    quint16 calculateCrc();
    bool checkCrc() const ;
    /// Same goes with the length method
    quint16 length() const;
    */
/*
private:
    /// This message contains payloads from several different messages and two of them are of variable size
    /// This means that the class is easier to implement when a separate QByteArray is used for different payloads
    /// This also means that a new toByteArray-serialization method must be used
    /// @note The default payload QByteArray (m_payload) is used for the "New session payload"
    QByteArray m_payload1;  /// Open request
    QByteArray m_payload2;  /// Dialog template
    QByteArray m_payload3;  /// Put shell template
    /// @todo Should most likely redo this class. Instead of separate QByteArrays use one buffer and have four
    /// pointers point in the middle or something. But that would probably mean revising ALL of the message classes and that's too much work for now
    /// This separate payloads business was the simplest and quickest way to do this, but it also means that a lot of the MPipeMessage class's methods
    /// must either be rewritten or just hidden (like these below here)
    QByteArray payload() const ;
    void setPayload(QByteArray payload);
    void clearPayload();

    void appendPayloadData(quint8);
    bool popPayloadData(quint8&);*/
};

class MPipe_Agaidi_TXDone : public ALPMessage
{
private:
    MPipe_Agaidi_TXDone();
public:
    QueryAPI::CommandType commandType() const;
    QueryAPI::Opcode opCode() const;

    quint8 commandData() const;
};

class MPipe_Agaidi_LogISFFile : public ALPMessage
{
private:
    MPipe_Agaidi_LogISFFile();
public:
    quint8 isfId() const;
    quint8 offset() const;
    QByteArray fileData() const;
};

class MPipe_Agaidi_ATTRequest : public ALPMessage
{
private:
    MPipe_Agaidi_ATTRequest();
public:
    quint16 timeToATT();
};

//class MPipe_Agaidi_BeaconListenDone : public ALPMessage
//{
//private:
//    MPipe_Agaidi_BeaconListenDone();
//};

class MPipe_Agaidi_ShellDataToSRAMSlot : public ALPMessage
{
public:
    MPipe_Agaidi_ShellDataToSRAMSlot(bool respond);

    void setShellData(quint8 slot, quint8 sourcePort, quint8 destPort, const QByteArray &data);
};

class MPipe_Agaidi_ShellDataToSRAMSlotResponse : public ALPMessage
{
private:
    MPipe_Agaidi_ShellDataToSRAMSlotResponse();

public:
//    void setShellData(quint8 slot, quint8 sourcePort, quint8 destPort, const QByteArray &data);
};


/// Application command classes

class MPipe_Agaidi_ApplicationCommand : public ALPMessage
{
public:
    enum ApplicationCommand
    {
        StartRSSIMeasurementAppCommand = 1,
        ErroneousAppCommand
    };

    ApplicationCommand applicationCommand() const;

protected:
    MPipe_Agaidi_ApplicationCommand(ApplicationCommand appCommand, bool respond);
};

class MPipe_Agaidi_StartB2BRssiMeasurement : public MPipe_Agaidi_ApplicationCommand
{
public:
    MPipe_Agaidi_StartB2BRssiMeasurement(quint16 b2bTime, quint16 b2aTime, quint8 transmissions, quint8 b2bChannel, quint8 b2aChannel, bool respond);

    int b2bTime();
    int b2aTime();
    int transmissions();
    int b2aChannel();
    int b2bChannel();
private:
    MPipe_Agaidi_StartB2BRssiMeasurement();
};

#endif // AGAIDIALPMESSAGES_H
