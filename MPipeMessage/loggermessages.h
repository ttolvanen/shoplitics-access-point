#ifndef LOGGERMESSAGES_H
#define LOGGERMESSAGES_H

#include <QtEndian>
#include "mpipemessage.h"
#include "common.h"

class MPipe_Logger_APEvent : public ALPMessage
{
public:
    Client::EventType eventType();
    quint32 eventCode();
    QString message();
//    QString details();

protected:
    MPipe_Logger_APEvent();
};

class MPipe_Logger_TagEvent : public MPipe_Logger_APEvent
{
public:
    QString tagID() { return "UNIMPLEMENTED!" ;}

protected:
    MPipe_Logger_TagEvent();
};

#endif // LOGGERMESSAGES_H
