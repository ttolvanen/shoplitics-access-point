#ifndef CLIENTCOMMUNICATIONHANDLER_H
#define CLIENTCOMMUNICATIONHANDLER_H

#include <QObject>
#include <QPointer>
#include <QUuid>
#include <QNetworkInterface>
#include "controller_conf.h"
#include "backendrestconnection.h"
#include "actions/action.h"
#include "tag.h"
#include "basiccommunication.h"
#include "dash7endpoint.h"
#include "dash7client.h"
#include "dash7server.h"
#include "displaydevice.h"
#include "mpipemessage.h"
#include "responsemessages.h"
#include "agaidiapimessages.h"
#include "loggermessages.h"
#include "parser.h"


class ControllerCore : public QObject
{
    Q_OBJECT

public:
    explicit ControllerCore(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                            DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend, QString apID, QObject *parent = 0);

    explicit ControllerCore(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                            DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend, const QVariantMap map, QObject *parent = 0);

    const QString vid() const
    {
        return m_apId.left(2) + m_apId.right(2);
    }

signals:
    void exitEventLoop();    /// Used to quit the program when updating

    void actionsReceived();
    void parametersReceived();

    ///// Should we just use the UI signal vpnStatus instead of these two? Seems a bit overkill to have 3 signals for almost the same thing
    //void vpnConnected();
    //void vpnDisconnected();

    /// UI signals
    void rawOutput(const QString &output) const;
    void vpnStatus(const QString &m_vpnServerAddress, bool vpnConnected, const QString &vpnIp);

protected slots:
    void shutDown();
    /// @todo Implement this method for Actions that are common for all different Core types
    virtual void newActions(const QVariant &actionsJSON) = 0;
    /// Handles messages sent by the DASH7Client interface
    virtual void messageHandler(const MPipeMessage &receivedMsg);
    /// Handles backend responses
    virtual void backendResponseHandler(BackendRestConnection::RestRequestType requestType, QVariant responseData = 0);

    /// Removes done and deleted Actions from the owner's action queue
    virtual void actionDeletedFromBackend(const QString &actionID);

    /// Used to parse the Get AP Parameters response
    virtual bool setParameters(const QVariantMap &parameters);

    /// Connected to an AP Action's actionStopped signal
    /// @todo This should probably be renamed to actionStopped since it's used by other than AP Actions as well
    virtual void apActionStopped(Action *action);
    /// Connected to an AP Action's actionPaused signal
    virtual void apActionPaused(Action *action);

    /// AP Action handler
    virtual void actionHandler();

    /**
     * @brief removeDoneAPAction Removes a done AP action.
     * @note This should only be used to delete backend Actions where the ID is guaranteed to be unique
     * @param actionId The ID of the action to be deleted
     * @return True if Action was found in the list and was done or if the list was empty
     */
    bool removeDoneAPAction(const QString &actionId);

    /**
     * @brief removeDoneAPAction Removes a done AP action.
     * @param action A pointer to the Action we are trying to delete
     * @return True if Action was found in the list and was done or if the list was empty
     */
    bool removeDoneAPAction(Action *action);

    /// Queries the backend for more actions
    virtual void queryBackend();

    void updateTagStatus(const QString &tagID, qint8 rssi, float voltage);

//    virtual void newTags(const QVariant &actionsJSON) = 0;

    virtual void saveControllerData() const = 0;
    virtual QVariantMap toMap() const;

    bool updateVpnServerAddress(const QString &serverAddress) const;

    bool checkForVpnConnection(const QString &interfaceName = "tap0");

protected:
    QString m_apId;
    /// Used to store AP related actions
    QList<Action*> m_apActions;
    /// Currently pending AP Action
    QPointer<Action> m_pendingAction;

    /// Client interface classes
    BasicCommunication *m_comm;
    DASH7Endpoint *m_endpoint;
    DASH7Client *m_client;
    DASH7Server *m_server;
    DisplayDevice *m_display;
    /// Backend REST connection class
    BackendRestConnection *m_backend;


//    /// Latest ActionID/SerialNum
//    quint64 m_latestActionID;


//    /// A list of pending/unresolved REST requests
//    QList<QPointer<RestRequest> > m_backendRequests;
//    /// The maximum amount of backend requests allowed in the m_backendRequests list
//    int m_maxBackendRequests;
    /// Used for periodical ActionQueue queries
    /// @todo Remove these separate interval ints and use the QTimer::interval instead.
    QTimer *m_actionQueryTimer;
    int m_actionQueryInterval;
    /// Used to periodically save program data to disk
    QTimer *m_backupTimer;
    int m_backupTimerInterval;

//    int m_restRequestTimeout;
    int m_defaultSyncTrainLength;   ///< Only used in P2D-case?

    QDateTime m_lastActionQuery;

    bool m_vpnConnected;
    QString m_vpnIp;
    QString m_vpnServerAddress; ///< This is stored here to make sure that we don't read/write the client.conf file unnecessarily
};

#endif // CLIENTCOMMUNICATIONHANDLER_H
