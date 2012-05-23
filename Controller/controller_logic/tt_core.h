#ifndef TT_CORE_H
#define TT_CORE_H

#include "controllercore.h"
#include "actions/contentactions.h"

class TT_Core : public ControllerCore
{
    Q_OBJECT
public:
    explicit TT_Core(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, quint64 apID, QObject *parent = 0);

signals:
    void getContent(quint64 apID);

public slots:
    /// Handles messages sent from Client (mostly AoF & TX Done messages)
    void messageHandler(const MPipeMessage &receivedMsg);


    void newActions(const QVariant &actionsJSON);

    /// AP Action handler
    void actionHandler(Action *action);
};

#endif // TT_CORE_H
