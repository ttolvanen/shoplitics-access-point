#ifndef SYSTEMAPIMESSAGES_H
#define SYSTEMAPIMESSAGES_H

#include "mpipemessage.h"

namespace SystemAPI
{
    enum Addressing
    {
        UNICAST   = 0x00,
        BROADCAST = 0x40,
        ANYCAST   = 0x80,
        MULTICAST = 0xC0,
        /// Used in error situations
        Unknown_Addressing
    };
}

/// System initialization message

/// New session message
class MPipe_System_NewSession : public ALPMessage
{
public:
    MPipe_System_NewSession(bool respond);

    void setSessionData(quint8 channel, quint8 subnet, quint8 subnetMask, quint8 frameControlFlags, quint8 frameControlFlagMask, quint16 timeout, const QByteArray &dllsHeader);
    bool getSessionData(quint8& channel, quint8& subnet, quint8& subnetMask, quint8& flags, quint8& flagMask, quint16& timeout, QByteArray &dllsHeader);

protected:
    MPipe_System_NewSession();
};

/// Open request message
class MPipe_System_OpenRequest : public ALPMessage
{
public:
    MPipe_System_OpenRequest(SystemAPI::Addressing addrOption, bool respond);

    /// Unicast - VID
    bool setVID(quint16 id);

    /// Unicast - UID
    bool setUID(quint64 id);

    /// Anycast
    bool setAnycastData(const quint8 hopCode, const quint8 hopExt, const QByteArray& originID, const QByteArray& destID);

    SystemAPI::Addressing getAddressOption();

    /// Unicast
    bool getID(QByteArray& data);

    /// Anycast
    bool getAnycastData(quint8& hopCode, quint8& hopExt, QByteArray& originID, QByteArray& destID);

protected:
    MPipe_System_OpenRequest();
};


/// Close request message
class MPipe_System_CloseRequest : public ALPMessage
{
public:
    MPipe_System_CloseRequest(bool respond);
private:
    MPipe_System_CloseRequest();
};

/// Start dialog message
class MPipe_System_StartDialog : public ALPMessage
{
public:
    MPipe_System_StartDialog(bool respond);
private:
    MPipe_System_StartDialog();
};

/// Start flood message
class MPipe_System_StartFlood : public ALPMessage
{
public:
    MPipe_System_StartFlood(quint16 duration, bool respond);
private:
    MPipe_System_StartFlood();
};

/// System response message
/// Used for all responses to system API messages
class MPipe_System_Response : public ALPMessage
{
public:
    quint16 retVal() const;
private:
    MPipe_System_Response();
};

#endif // SYSTEMAPIMESSAGES_H
