#ifndef SC1_CONTROLLERLOGIC_H
#define SC1_CONTROLLERLOGIC_H

#include <QObject>
#include "mpipemessage.h"
#include "responsemessages.h"
#include "agaidiapimessages.h"
#include "tag.h"
//#include "clientcommunicationhandler.h"

class ClientCommunicationHandler;

class ControllerLogic : public QObject
{
    Q_OBJECT
public:
    ControllerLogic();
    ControllerLogic(ClientCommunicationHandler *commHandler);
    
signals:
    void getContent(quint64 apID);
    
public slots:
    /// Handles messages sent from Client (mostly AoF & TX Done messages)
    void messageHandler(const MPipeMessage &receivedMsg);

    /// AP Action handler
    void actionHandler(Action *action);

    void setClientCommunicationHandlerObject(ClientCommunicationHandler *commHandler)
    {
        m_commHandler = commHandler;
    }

private slots:
    void attElapsed();

private:
    ClientCommunicationHandler *m_commHandler;

    QTimer *m_attTimer;
    int m_att;  /// @todo Do we need this separate int or can we just use the interval property of the m_attTimer?

    /// Used to calculate how many AP actions can be run back to back
    quint8 m_currentActionCount;
};

#endif // SC1_CONTROLLERLOGIC_H
