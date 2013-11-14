/// ======================================================================
///
/// Copyright (C) 2013, Agaidi Oy
/// All Rights Reserved
///
/// =======================================================================
///
/// @file       clientaction.h
/// @author     Matti Nordström / AGAIDI Oy
/// @version    V1.1
/// @date       22 May 2013
/// @brief      ClientAction base class
/// @ingroup    Action
///
/// =======================================================================

#ifndef CLIENTACTION_H
#define CLIENTACTION_H

#include "action.h"

#include "basiccommunication.h"
#include "dash7client.h"
#include "dash7server.h"
//#include "dash7endpoint.h"
//#include "displaydevice.h"

class ClientAction : public Action
{
    Q_OBJECT
public:
    virtual ~ClientAction() {}
    virtual QVariantMap toMap() const;
    void setClientInterfaceObjects(BasicCommunication *comm, DASH7Client *client, DASH7Server *server)
    {
        m_comm   = comm;
        m_client = client;
        m_server = server;
    }

    bool useSyncTrain() const
    {
        return m_useSyncTrain;
    }

    bool operator==(const ClientAction &other)
    {
#if defined(Q_WS_WIN32)
        return Action::operator ==((const Action&)other)
#else
        return Action::operator==(dynamic_cast<const Action&>(other))
#endif
            && this->m_targetId     == other.m_targetId 
            && this->m_useSyncTrain == other.m_useSyncTrain;
    }

    QString targetId() const
    {
        return m_targetId;
    }

public slots:
    void setSyncTrain(bool state)
    {
        m_useSyncTrain = state;
    }

protected:
    ClientAction(const QMap<QString, QVariant> &actionData);
    ClientAction(const QString &actionId, Action::Type actionType, const QString &apId); ///< For local ClientActions
    ClientAction(const QString &actionId, Action::Type actionType, const QString &apId, const QString &targetId, bool useSyncTrain, quint16 syncTrainLength = 0); ///< For remote ClientActions

    /// Pointers to Client objects
    BasicCommunication *m_comm;
    DASH7Server        *m_server;
    DASH7Client        *m_client;
    //DASH7Endpoint *m_endpoint;
    //DisplayDevice *m_display;
    
    QString m_targetId;
    bool    m_useSyncTrain;
    quint16 m_syncTrainLength;
};

#endif //CLIENTACTION_H

