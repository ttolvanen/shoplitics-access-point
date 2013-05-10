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
    ClientAction(const QMap<QString, QVariant> &actionData);
    virtual ~ClientAction() {};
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
        return Action::operator==(dynamic_cast<const Action&>(other))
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
    /// Pointers to Client objects
    BasicCommunication *m_comm;
    DASH7Server        *m_server;
    DASH7Client        *m_client;
    //DASH7Endpoint *m_endpoint;
    //DisplayDevice *m_display;
    
    QString m_targetId;
    bool    m_useSyncTrain;
};

#endif //CLIENTACTION_H

