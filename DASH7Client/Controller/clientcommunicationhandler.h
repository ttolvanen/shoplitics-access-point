#ifndef CLIENTCOMMUNICATIONHANDLER_H
#define CLIENTCOMMUNICATIONHANDLER_H

#include <QObject>
#include "action.h"
#include "tag.h"
#include "basiccommunicationinterface.h"
#include "dash7endpointinterface.h"
#include "dash7clientinterface.h"
#include "dash7serverinterface.h"
#include "displaydeviceinterface.h"
#include "mpipemessage.h"
#include "responsemessages.h"

using namespace com::agaidi;

class ClientCommunicationHandler : public QObject
{
    Q_OBJECT
public:
    explicit ClientCommunicationHandler(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                                        DASH7Server *server, DisplayDevice *disp, QObject *parent = 0);

signals:
    void deleteActionFromBackend(const QString &actionID);
    void sendTagRSSIToBackend(const QString &uid, quint8 rssi);
    void sendTagVoltageToBackend(const QString &uid, quint8 voltage);

public slots:
//    void queueNewActions(QList<Action*> actions);
    void newActions(const QVariant &actionsJSON);
    /// Handles messages sent by the DASH7Client interface
    void messageHandler(const MPipeMessage &receivedMsg);

    /// Connected to Backend Handler's actionDeletedFromBackend signal, removes done and deleted signals from tag's action queue
    void actionDeletedFromBackend(const QString &actionID);

private:
    /// Used to store all the tags that are this AP's responsibility (Key is tag id, value is a pointer to a Tag object)
    QHash<quint64, Tag*> m_tags;
    /// Used to store AP related actions
    QList<Action*> m_apActions;
    /// Currently pending Action
    Action *m_pendingAction;
    /// @todo This should be tag specific value in the future!
    float m_voltageBase;

    /// D-BUS interface classes
    BasicCommunication *m_comm;
    DASH7Endpoint *m_endpoint;
    DASH7Client *m_client;
    DASH7Server *m_server;
    DisplayDevice *m_disp;
};

#endif // CLIENTCOMMUNICATIONHANDLER_H
