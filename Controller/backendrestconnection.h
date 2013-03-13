#ifndef BACKENDRESTCONNECTION_H
#define BACKENDRESTCONNECTION_H

#include "controller_conf.h"
#include <QSslConfiguration>
//#include <QRegExp>
#include <QObject>
#include <QDebug>
//#include <QHash>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QVariantList>
#include <QVariantMap>
#include <QDateTime>
#include <QStringList>
#include <QTimer>
#include <QQueue>
#include <QPointer>
#include <parser.h>
#include <serializer.h>
#include "common.h"

class RestRequest;


class BackendRestConnection : public QObject
{
    Q_OBJECT
public:
    BackendRestConnection(int serverID, QString serverAddress, int serverPort, QString serverPath, QUrl authServerUrl, QString authClientID, QString authClientSecret, QObject *parent = 0);
    BackendRestConnection(int serverID, QString serverAddress, int serverPort, QString serverPath, QObject *parent = 0);
    BackendRestConnection(int serverID, QVariantMap map, QObject *parent = 0);

    enum RESTRequestTypes
    {
        GetAPActions = 0,
        GetAllAPActions,
        DeleteAPAction,

        GetContent,
        GetAllContent,

        PostRssiRecords,

        PutTagStatus,
        PostTagEvent,

        GetAp,
        PostApEvent,
        PutApStatus,
        /// This is for ecoSign(?)
        GetApTags,

        /// These two are for p2d compatibility
        PostRtls,
        PutGPSFix,

        InvalidType
    };

    QVariantMap toMap() const; /// Used when saving class data to disk

    void setApId(const QString &apId)
    {
        m_apId = apId.toUpper();
    }

    QString apId() const
    {
        return m_apId;
    }

private:
    QString m_apId;

    int m_serverID;
    quint32 m_requestIDCounter;

    QNetworkAccessManager *m_network;
    QString m_serverAddress;
    QString m_serverPath;
    int m_serverPort;

    /// Used to disable/enable OAuth
    bool m_useOAuth;
    QString m_token;
    QDateTime m_tokenTimeStamp;
    /// Used to check if there is already a pending token request
    bool m_tokenRequestPending;

    int m_maxRunningRequests;

    QUrl m_authServerUrl;
    QString m_authClientID;
    QString m_authClientSecret;

    QQueue<RestRequest *> m_requestQueue;
    /// Contains all the running RestRequests
    QList<RestRequest *> m_runningRequestsList;
    /// The maximum amount of backend requests allowed in the m_requestQueue
    int m_maxPendingBackendRequests;
    int m_restRequestTimeout;

    /// Prepares a QNetworkRequest object for a request
    bool newRequest(QNetworkRequest &request, QUrl url, bool bypassRequestCountCheck);
    /// Used to check if a REST request was successful
    bool isReplyOK(QNetworkReply *reply, QNetworkAccessManager::Operation operation);

    int maxRunningRequests() const
    {
        return m_maxRunningRequests;
    }

    QString urlBase()
    {
        return m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/accesspoint/" + m_apId;
    }

signals:
    void response(int serverID, /*bool ok,*/ RESTRequestTypes requestType, QVariant responseData = 0);

public slots:
    /// Get all Actions for this AP that are newer than the given ActionID
    bool getActions(const QString &minActionID);
    /// Get all Actions for this AP
    bool getAllActions();
    /// Delete single Action
    bool deleteAction(const QString &actionID);

    bool getContent(quint16 latestSerialNo);
    bool getAllContent();

    bool postRssiRecords(const QVariantList &rssiRecords);

    bool putTagStatus(const QString &tagID, const QVariantMap &status);
    /// Log a Tag event to the backend
    bool postTagEvent(const QString &tagID, Client::EventType eventType, const QString &message, const QString &details);

    /// Get AP parameters & info
    bool getAp();
    /// Log an AP event to the backend
    bool postApEvent(Client::EventType eventType, const QString &message, const QString &details);
    /// Send AP status update to backend
    bool putApStatus(const QVariantMap &status);

    /// Obsolete ecoSign request
    bool getApTags(const QString &apID);

    /// P2D requests
    bool postRtls(const QString &apID, const QString &tagID, const qint8 rssi, const quint8 voltage, const QVariantMap &RTLSData);
    bool putGpsFix(const QString &apID, const QString &latitude, const QString &longitude, int fix, const QString &timestamp);

    void setMaxRunningRequests(const int maxRequests)
    {
        /// Change the value only if the new one is OK
        if(maxRequests > 0) m_maxRunningRequests = maxRequests;
    }

    void setMaxPendingBackendRequests(const int maxPendingRequests)
    {
        if(maxPendingRequests > 0) m_maxPendingBackendRequests = maxPendingRequests;
    }

    void setRestRequestTimeout(const int timeout)
    {
        if(timeout > -1) m_restRequestTimeout = timeout;
    }

    /// Token fetching functions
    void requestToken(bool force = false);
private slots:
    void receivedToken();

    /// Used for embedded SSL error workaround
    void sslErrorHandler(/*QNetworkReply* qnr, */const QList<QSslError> & );

    /// Takes the first request from the m_requestQueue and starts it if it can
    bool startNextRequest();

    void getRequestFinished();
    void putRequestFinished();
    void postRequestFinished();
    void deleteRequestFinished();

    void authenticationRequiredError(QNetworkReply *reply, QAuthenticator *authenticator);
    void requestError(QNetworkReply::NetworkError error);
    void requestSslError(QList<QSslError> errorList);

    bool unCompressResponse(QByteArray &data);
};

/**
 * @brief The RestRequest class represents a single request to the backend REST interface
 * @todo This class should probably be inherited from the QNetworkRequest (or -Reply?) object in the future, because they share many parameters (like the url)
 */
class RestRequest : public QObject
{
    Q_OBJECT
public:
    RestRequest(QNetworkAccessManager::Operation operation, BackendRestConnection::RESTRequestTypes requestType, const QUrl &url, int id, const QByteArray &requestData)
    {
        m_requestId = id;
//        m_pending = false;
        m_requestCounter = 0;
        m_operation = operation;
        m_requestType = requestType;
        m_url = url;
        m_data = requestData;
    }

    RestRequest(QNetworkAccessManager::Operation operation, BackendRestConnection::RESTRequestTypes requestType, const QUrl &url, int id)
    {
        m_requestId = id;
//        m_pending = false;
        m_requestCounter = 0;
        m_operation = operation;
        m_requestType = requestType;
        m_url = url;
    }

    RestRequest(const QVariantMap map)
    {
        m_requestId = map.value("RequestID").toUInt();
        m_requestCounter = map.value("RequestCounter").toUInt();

        if(map.contains("RequestType"))
        {
            m_requestType = static_cast<BackendRestConnection::RESTRequestTypes>(map.value("RequestType").toInt());
        }
        else
        {
            m_requestType = BackendRestConnection::InvalidType;
        }

        m_operation = static_cast<QNetworkAccessManager::Operation>(map.value("Operation").toInt());
        m_data = map.value("RequestData").toByteArray();
        m_url = map.value("Url").toString();
//        m_pending = false;
    }

    QVariantMap toMap() const
    {
        QVariantMap map;
        map.insert("RequestID", m_requestId);
        map.insert("RequestCounter", m_requestCounter);
        map.insert("RequestType", m_requestType);
        map.insert("Operation", m_operation);
        map.insert("RequestData", m_data);
        map.insert("Url", m_url);
        return map;
    }

//    void finished()
//    {
//        m_pending = false;
//    }

    void setResponseData(const QVariant &data)
    {
        m_responseData = data;
    }

    QVariant responseData() const
    {
        return m_responseData;
    }

    QNetworkAccessManager::Operation operation() const
    {
        return m_operation;
    }

    BackendRestConnection::RESTRequestTypes type() const
    {
        return m_requestType;
    }

    const QUrl url() const
    {
        return m_url;
    }

    const QByteArray &data() const
    {
        return m_data;
    }

    void attachTimer(QTimer *timer)
    {
        delete m_timer;
        m_timer = timer;
        m_timer->setParent(this);
    }

    void setTimerInterval(int timeout)
    {
        if(m_timer)
        {
            m_timer->setInterval(timeout);
        }
    }

    void startTimer(int timeout)
    {
        if(m_timer)
        {
            m_timer->setInterval(timeout);
            m_timer->start();
        }
    }

    void startTimer()
    {
        if(m_timer)
        {
            m_timer->start();
        }
    }

    void setId(const int id)
    {
        m_requestId = id;
    }

    int id() const
    {
        return m_requestId;
    }

private slots:
    void downloadProgress(qint64 bytesReceived, qint64 bytesTotal)
    {
        /// Refresh timer
        if(m_timer)
        {
            m_timer->start();
        }
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Download progress, received"
                 << bytesReceived << "bytes out of" << bytesTotal;
    }

    void uploadProgress(qint64 bytesSent, qint64 bytesTotal)
    {
        /// Refresh timer
        if(m_timer)
        {
            m_timer->start();
        }
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Upload progress, sent"
                 << bytesSent << "bytes out of" << bytesTotal;
    }

private:
    BackendRestConnection::RESTRequestTypes m_requestType;
    QNetworkAccessManager::Operation        m_operation;
    QByteArray                              m_data;
    quint32                                 m_requestId;  /// This is used to identify the response
//        QDateTime                               timestamp;
    QUrl                                    m_url;
//    bool                                    m_pending;
    quint8                                  m_requestCounter;
    QPointer<QTimer>                        m_timer;
    QVariant                                m_responseData;
};

#endif // BACKENDRESTCONNECTION_H
