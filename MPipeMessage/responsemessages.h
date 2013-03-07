#ifndef RESPONSEMESSAGES_H
#define RESPONSEMESSAGES_H

#include "mpipemessage.h"

/// @note All constructors are private or protected because we never have to send these files so they are always constructed
/// from a received QByteArray with MPipeMessage::MPipeMessage(const QByteArray&)

/// Base class for response messages
class MPipe_Response_Message : public ALPMessage
{
public:
    quint8 getFlags() const;
    QString getSenderID() const;
    qint8 getRSSI() const;

protected:
    MPipe_Response_Message(ALP::DirectiveCMD dirCMD, bool respond) : ALPMessage(ALP::DirID_Response, dirCMD, respond) {}
    MPipe_Response_Message();
};

/// ISF Query response
class MPipe_Response_ISFQuery : public MPipe_Response_Message
{
public:
    bool getPayloadData(quint8& fileID, quint8& offset, QByteArray& data) const;

private:
    MPipe_Response_ISFQuery();
};

/// Datastream response
class MPipe_Response_Datastream : public MPipe_Response_Message
{
public:
    MPipeMessage* getResponseALP() const;

private:
    MPipe_Response_Datastream();

};

/// Inventory response
class MPipe_Response_Inventory : public MPipe_Response_Message
{
private:
    MPipe_Response_Inventory();
};

/// Shell command response
class MPipe_Response_ShellCommand : public MPipe_Response_Message
{
public:
    bool getShellResponseData(quint8& sourcePort, quint8& destinationPort, QByteArray& data) const;

private:
    MPipe_Response_ShellCommand();
};

/// Announcement of File message (Actually the same message as ISF Query response but is received in different situation)
class MPipe_AnnouncementOfFile : public MPipe_Response_ISFQuery
{
    /// @note These two methods can't be used, there will be AoF messages with different/additional contents than flags&voltage
//public:
//    quint8 getFlags() const;
//    quint8 getVoltage() const;
private:
    MPipe_AnnouncementOfFile();
};

#endif // RESPONSEMESSAGES_H
