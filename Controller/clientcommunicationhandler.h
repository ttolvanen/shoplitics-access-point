#ifndef CLIENTCOMMUNICATIONHANDLER_H
#define CLIENTCOMMUNICATIONHANDLER_H

#include "controller_conf.h"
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
#include "agaidiapimessages.h"

class ControllerLogic;

#if CONTROLLER_LOGIC == CL_SC1
#include "sc1_controllerlogic.h"
#elif CONTROLLER_LOGIC == CL_SC2
#include "sc2_controllerlogic.h"
#elif CONTROLLER_LOGIC == CL_TT
#include "tt_controllerlogic.h"
#endif


using namespace com::agaidi;

class ClientCommunicationHandler : public QObject
{
    Q_OBJECT
    friend class ControllerLogic;

public:
    explicit ClientCommunicationHandler(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                                        DASH7Server *server, DisplayDevice *disp, quint64 apID, QObject *parent = 0);

signals:
    void actionDone(const QString &actionID);
    void sendTagStatusToBackend(quint64 uid, quint8 rssi, float voltage);
    void sendTagRSSIToBackend(quint64 uid, quint8 rssi);
    void sendTagVoltageToBackend(quint64 uid, float voltage);

    void newTagFound(quint64 tagID);

public slots:
    void newActions(QList<Action *> actions);
    /// Handles messages sent by the DASH7Client interface
    void messageHandler(const MPipeMessage &receivedMsg);

    /// Connected to Backend Handler's actionDeletedFromBackend signal, removes done and deleted Actions from tag's action queue
    void actionDeletedFromBackend(const QString &actionID);

    /// Connected to BackendRESTConnection's defaultTagParameters signal
    void updateDefaultTagParameters(QHash<QString, QHash<int, QByteArray> > *defaultTagParams);

    /// Connected to an AP Action's actionDone signal
    void apActionDone(const QString &actionID, bool local);

    /// AP Action handler
    void actionHandler();

    /// Removes a done AP action
    bool removeDoneAPAction(const QString &actionID);

private:
    quint64 m_apID;
    /// Used to store all the tags that are this AP's responsibility (Key is tag id, value is a pointer to a Tag object)
    QHash<quint64, Tag*> m_tags;
    /// Used to store AP related actions
    QList<Action*> m_apActions;
    /// Currently pending AP Action
    Action *m_pendingAction;
    /// Used to calculate how many AP actions can be run back to back
    quint8 m_currentActionCount;
    /// Application specific Controller logic
    ControllerLogic *m_cLogic;

    /// Default Tag parameters
    QHash<QString, QHash<int, QByteArray> > *m_defaultTagParams;

    /// D-BUS interface classes
    BasicCommunication *m_comm;
    DASH7Endpoint *m_endpoint;
    DASH7Client *m_client;
    DASH7Server *m_server;
    DisplayDevice *m_disp;
};

#endif // CLIENTCOMMUNICATIONHANDLER_H
