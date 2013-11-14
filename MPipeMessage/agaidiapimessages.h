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
