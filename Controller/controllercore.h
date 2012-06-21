#ifndef CLIENTCOMMUNICATIONHANDLER_H
#define CLIENTCOMMUNICATIONHANDLER_H

#include "controller_conf.h"
#include <QObject>
#include "actions/action.h"
#include "tag.h"
#include "basiccommunicationinterface.h"
#include "dash7endpointinterface.h"
#include "dash7clientinterface.h"
#include "dash7serverinterface.h"
#include "displaydeviceinterface.h"
#include "mpipemessage.h"
#include "responsemessages.h"
#include "agaidiapimessages.h"

//class ControllerLogic;




using namespace com::agaidi;

class ControllerCore : public QObject
{
    Q_OBJECT

public:
    explicit ControllerCore(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                                        DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, quint64 apID, QObject *parent = 0);

signals:
    void actionDone(const QString &actionID);
    void sendTagStatusToBackend(quint64 uid, qint8 rssi, float voltage);
    void sendTagRSSIToBackend(quint64 uid, qint8 rssi);
    void sendTagVoltageToBackend(quint64 uid, float voltage);
    void getAction(const QString &actionID);

    void newTagFound(quint64 tagID);

public slots:
//    void newActions(QList<Action *> actions);
    void newActionIDs(QMap<QString,QString>);
    virtual void newActions(const QVariant &actionsJSON) = 0;
    virtual void newAction(const QVariant &actionJSON) = 0;
    /// Handles messages sent by the DASH7Client interface
    virtual void messageHandler(const MPipeMessage &receivedMsg);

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

protected:
    quint64 m_apID;
    /// Used to store all the tags that are in this AP's area (Key is tag id, value is a pointer to a Tag object)
    QHash<quint64, Tag*> m_tags;
    /// Used to store AP related actions
    QList<Action*> m_apActions;
    /// Currently pending AP Action
    Action *m_pendingAction;

    /// Default Tag parameters
    QHash<QString, QHash<int, QByteArray> > *m_defaultTagParams;

    /// D-BUS interface classes
    BasicCommunication *m_comm;
    DASH7Endpoint *m_endpoint;
    DASH7Client *m_client;
    DASH7Server *m_server;
    DisplayDevice *m_display;
    /// Backend REST connection class
    // /// @note This is here just to connect signals (from Actions) to the backend's slots when needed (and vice versa).
    // /// @note All communication between the BackendRESTConnection object & other objects should be through signals connected with Qt:QueuedConnection (?)
    // /// @todo We should test if the QueuedConnection actually helps or not
    BackendRESTConnection *m_backend;


    struct RESTRequest
    {
//        enum RequestState
//        {
//            failed  = 0,
//            pending = 1
//        };

        BackendRESTConnection::RESTRequestTypes requestType;
        QList<QVariant>                         parameters;
        quint32                                 requestID;  /// This is given by the called request method if the request done successfully. It's used to identify the response
        QDateTime                               timestamp;
        bool                                    pending;
    };

    /// A list of pending/unresolved REST requests
};

#endif // CLIENTCOMMUNICATIONHANDLER_H
