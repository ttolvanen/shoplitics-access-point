#ifndef SC1_CONTROLLERLOGIC_H
#define SC1_CONTROLLERLOGIC_H

#include <QObject>
#include "mpipemessage.h"
#include "responsemessages.h"
#include "agaidiapimessages.h"
#include "tag.h"
#include "controllercore.h"
#include "actions/contentactions.h"

class SC1_Core : public ControllerCore
{
    Q_OBJECT
public:
//    ControllerLogic(){}
    explicit SC1_Core(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, quint64 apID, QObject *parent = 0);
    
signals:
    void getContent(quint64 apID);
    
public slots:
    /// Handles messages sent from Client (mostly AoF & TX Done messages)
    void messageHandler(const MPipeMessage &receivedMsg);

    /// AP Action handler
    void actionHandler(Action *action);

    void setClientCommunicationHandlerObject(ControllerCore *commHandler)
    {
        m_commHandler = commHandler;
    }

private slots:
    void attElapsed();

private:

    QTimer *m_attTimer;
    int m_att;  /// @todo Do we need this separate int or can we just use the interval property of the m_attTimer?

    /// Used to calculate how many AP actions can be run back to back
    quint8 m_currentActionCount;
};

#endif // SC1_CONTROLLERLOGIC_H
