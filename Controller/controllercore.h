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
#include "parser.h"

//class ControllerLogic;

//#define BACKEND_QUERY_TIMEOUT   5000


using namespace com::agaidi;

class ControllerCore : public QObject
{
    Q_OBJECT

public:
    explicit ControllerCore(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                            DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, QString apID, QObject *parent = 0);

    explicit ControllerCore(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                            DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, const QVariantMap map, QObject *parent = 0);

//    void setCommClassPointers(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
//                              DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend);

signals:
    void exitEventLoop();    /// Used to quit the program when updating

protected slots:
    void shutDown();
    virtual void newActions(const QVariant &actionsJSON) = 0;
    virtual bool newContent(const QVariant &content)     = 0;
    /// Handles messages sent by the DASH7Client interface
    virtual void messageHandler(const MPipeMessage &receivedMsg);
    /// Handles backend responses
    virtual void backendResponseHandler(bool ok, quint32 responseID, QVariant responseData = 0);

    /// Removes done and deleted Actions from tag's action queue
    void actionDeletedFromBackend(const QString &actionID);

//    /// Connected to BackendRESTConnection's defaultTagParameters signal
    void updateDefaultTagParameters(QHash<QString, QHash<int, QByteArray> > *defaultTagParams);
    /// Used to parse the Get AP Parameters response
    virtual void setParameters(const QVariantMap &parameters);

    /// @todo These two methods should probably be combined somehow
    /// Connected to a Tag Action's actionDone signal
    virtual void actionDone(const QString &actionID);
    /// Connected to an AP Action's actionDone signal
    virtual void apActionDone(const QString &actionID, bool local);
    /// Connected to an AP Action's actionFailed signal
    void apActionFailed(const QString &actionID, bool local, const QString &failMessage, const QString &actionDetails);

    /// posts a Tag Event to the backend
    void logTagEvent(const QString &targetID, Client::EventType eventType, const QString &message, const QString &details);
    /// posts an AP Event to the backend
    void logAPEvent(Client::EventType eventType, const QString &message, const QString &details);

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
    BackendRESTConnection *m_backend;


    /// Latest ActionID/SerialNum
    quint64 m_latestActionID;


    /// A list of pending/unresolved REST requests
    QList<RESTRequest*> m_backendRequests;
    /// The maximum amount of backend requests allowed in the m_backendRequests list
    int m_maxBackendRequests;
    /// Used for periodical backend queries (e.g. Querying the ActionQueue)
    QTimer *m_backendTimer;
    int m_backendQueryInterval;
    /// Used to periodically save program data to disk
    QTimer *m_backupTimer;
    int m_backupTimerInterval;

    int m_restRequestTimeout;
    int m_defaultSyncTrainLength;   /// Only used in C-3PO-case?
};

#endif // CLIENTCOMMUNICATIONHANDLER_H
