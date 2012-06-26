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


public slots:
    /// Handles messages sent from Client
    void messageHandler(const MPipeMessage &receivedMsg);

    void newActionIDs(QMap<QString,QString>);
    void newActions(const QVariant &actionsJSON);
    void newAction(const QVariant &actionJSON);

    /// AP Action handler
    void actionHandler(Action *action);

private:
    /// Used to temporarily store actions that are related (e.g. Image ContentUpload Actions) until they have all been downloaded from the backend
    QHash<QString, QList<QList<Action*> > > m_tempTagActionTable;
};

#endif // TT_CORE_H
