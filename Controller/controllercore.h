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
#include "qjson/parser.h"

//class ControllerLogic;

#define BACKEND_QUERY_TIMEOUT   5000


using namespace com::agaidi;

class ControllerCore : public QObject
{
    Q_OBJECT

public:
    explicit ControllerCore(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                                        DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, QString apID, QObject *parent = 0);

    ControllerCore(const QVariantMap map);

signals:
//    void actionDone(const QString &actionID);
//    void sendTagStatusToBackend(quint64 uid, qint8 rssi, float voltage);
//    void sendTagRSSIToBackend(quint64 uid, qint8 rssi);
//    void sendTagVoltageToBackend(quint64 uid, float voltage);
//    void getAction(const QString &actionID);

//    void newTagFound(quint64 tagID);
    void shutDown();    /// Used when updating software

protected slots:
//    void newActions(QList<Action *> actions);
//    virtual void newActionIDs(QMap<QString,QString>);
    virtual void newActions(const QVariant &actionsJSON) = 0;
//    virtual void newAction(const QVariant &actionJSON) = 0;
    virtual bool newContent(const QVariant &content)     = 0;
    /// Handles messages sent by the DASH7Client interface
    virtual void messageHandler(const MPipeMessage &receivedMsg);
    /// Handles backend responses
    virtual void backendResponseHandler(bool ok, quint32 responseID, QVariant responseData = 0);

    /// Removes done and deleted Actions from tag's action queue
    void actionDeletedFromBackend(const QString &actionID);

//    /// Connected to BackendRESTConnection's defaultTagParameters signal
    void updateDefaultTagParameters(QHash<QString, QHash<int, QByteArray> > *defaultTagParams);

    /// @todo These two methods should probably be combined somehow
    /// Connected to a Tag Action's actionDone signal
    virtual void actionDone(const QString &actionID);
    /// Connected to an AP Action's actionDone signal
    virtual void apActionDone(const QString &actionID, bool local);
    /// Connected to an AP Action's actionFailed signal
    void apActionFailed(const QString &actionID, bool local, const QString &failMessage, const QString &actionDetails);

    /// posts a Tag Event to the backend
    void logTagEvent(const QString &targetID, Client::EventType eventType, const QString &message, const QString &details);

    /// AP Action handler
    virtual void actionHandler();

    /// Removes a done AP action
    bool removeDoneAPAction(const QString &actionID);

    /// Queries the backend for more actions
    void queryBackend();


    void updateRSSI(const QString &tagID, qint8 rssi);
    void updateTagStatus(const QString &tagID, qint8 rssi, float voltage);

    void retryRequest(RESTRequest *request);

    virtual void newTags(const QVariant &actionsJSON) = 0;

//protected slots:
    virtual void saveControllerData() const = 0;
    virtual QVariantMap toMap() const;

protected:
//    quint64 m_apID;
    QString m_apID;
    /// Used to store all the tags that are in this AP's area (Key is tag id, value is a pointer to a Tag object)
    QHash<QString, Tag*> m_tags;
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


    /// Latest ActionID/SerialNum
    quint64 m_latestActionID;

//    /// Latest Content SerialNum
//    /// @note This is only used in SC Controller(?) It should be moved to SC1_Core.h
//    quint64 m_latestContentSerialNum;

    /// A list of pending/unresolved REST requests
    QList<RESTRequest*> m_backendRequests;
    /// The maximum amount of backend requests allowed in the m_backendRequests list
    int m_maxBackendRequests;
    /// Used for periodical backend queries (e.g. Querying the ActionQueue)
    QTimer *m_backendTimer;
    /// Used to periodically save program data to disk
    QTimer *m_saveTimer;
    int m_saveTimerInterval;
};

#endif // CLIENTCOMMUNICATIONHANDLER_H
