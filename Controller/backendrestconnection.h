#ifndef BACKENDRESTCONNECTION_H
#define BACKENDRESTCONNECTION_H

#include "controller_conf.h"
#include <QSslConfiguration>
#include <QRegExp>
#include <QObject>
#include <QDebug>
#include <QHash>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QVariantList>
#include <QVariantMap>
#include <QDateTime>
#include <QStringList>
#include <QTimer>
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
//        GetTag,

        GetAp,
        PostAPEvent,
        PutApStatus,
        /// This is for ecoSign(?)
        GetApTags,

        /// These two are for p2d compatibility
        PostRTLS,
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

    int m_runningRequests;
    int m_maxRunningRequests;

    QUrl m_authServerUrl;
    QString m_authClientID;
    QString m_authClientSecret;

    /// Prepares a QNetworkRequest object for a request
    bool newRequest(QNetworkRequest &request, QUrl url, bool bypassRequestCountCheck = false);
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

    void response(int serverID, bool ok, quint32 requestID, QVariant responseData = 0);


public slots:
    /// Get all Actions for this AP that are newer than the given ActionID
    bool getActions(const QString &minActionID, RestRequest *request = 0);
    /// Get all Actions for this AP
    bool getAllActions(RestRequest *request = 0);
    /// Delete single Action
    bool deleteAction(const QString &actionID, RestRequest *request = 0);

    bool getContent(quint16 latestSerialNo, RestRequest *request = 0);
    bool getAllContent(RestRequest *request = 0);

    bool postRssiRecords(const QVariantList &rssiRecords, RestRequest *request = 0);

    bool putTagStatus(const QString &tagID, const QVariantMap &status, RestRequest *request = 0);
    /// Log a Tag event to the backend
    bool postTagEvent(const QString &tagID, Client::EventType eventType, const QString &message, const QString &details, RestRequest *request = 0);
//    bool getTag(const QString &tagId, RestRequest *request);

    /// Get AP parameters & info
    bool getAp(RestRequest *request = 0);
    /// Log an AP event to the backend
    bool postApEvent(Client::EventType eventType, const QString &message, const QString &details, RestRequest *request = 0);
    /// Send AP status update to backend
    bool putApStatus(const QVariantMap &status, RestRequest *request = 0);

    /// Obsolete ecoSign request
    bool getApTags(const QString &apID, RestRequest *request = 0);

    /// P2D requests
    bool postRtls(const QString &apID, const QString &tagID, const qint8 rssi, const quint8 voltage, const QVariantMap &RTLSData, RestRequest *request = 0);
    bool putGpsFix(const QString &apID, const QString &latitude, const QString &longitude, int fix, const QString &timestamp, RestRequest *request = 0);

    void setMaxRunningRequests(const int maxRequests)
    {
        m_maxRunningRequests = maxRequests;
    }

    /// Token fetching functions
    void requestToken(bool force = false);
private slots:
    void receivedToken();

    /// Used for embedded SSL error workaround
    void sslErrorHandler(/*QNetworkReply* qnr, */const QList<QSslError> & );

    void getRequestFinished();
    void putRequestFinished();
    void postRequestFinished();
    void deleteRequestFinished();
    void authenticationRequiredError(QNetworkReply *reply, QAuthenticator *authenticator);
    void requestError(QNetworkReply::NetworkError error);
    void requestSslError(QList<QSslError> errorList);

    bool unCompressResponse(QByteArray &data);
};


class RestRequest : public QObject
{
    Q_OBJECT
public:
    RestRequest(int timeout = 20000)
    {
        requestID = 0;
        pending = false;
        timer.setSingleShot(true);
        timer.setInterval(timeout);
        requestCounter = 0;
        reply = NULL;
        QObject::connect(&timer, SIGNAL(timeout()), this, SLOT(timeout()));
    }

    RestRequest(const QVariantMap map)
    {
        requestID = map.value("RequestID").toUInt();
        requestCounter = map.value("RequestCounter").toUInt();

        if(map.contains("RequestType"))
        {
            requestType = (BackendRestConnection::RESTRequestTypes)map.value("RequestType").toInt();
        }
        else
        {
            requestType = BackendRestConnection::InvalidType;
        }

        parameters = map.value("Parameters").toList();

        reply = NULL;
        pending = false;
        timer.setSingleShot(true);
        if(map.contains("QueryTimeout"))
        {
            timer.setInterval(map.value("QueryTimeout").toInt()*1000);
        }
        else
        {
            timer.setInterval(20000);
        }
        QObject::connect(&timer, SIGNAL(timeout()), this, SLOT(timeout()));
    }

    QVariantMap toMap() const
    {
        QVariantMap map;
        map.insert("RequestID", requestID);
//        json.insert("Pending", pending);
        map.insert("RequestCounter", requestCounter);
        map.insert("RequestType", requestType);
        map.insert("Parameters", parameters);
        map.insert("QueryTimeout", timer.interval()/1000);
        return map;
    }

//    ~RESTRequest()
//    {
//        if(reply != NULL) reply->deleteLater();
//    }

signals:
    void requestTimedOut(RestRequest *request);

protected slots:
    void timeout()
    {
        emit requestTimedOut(this);
    }

    void finished()
    {
        pending = false;
    }

    void downloadProgress(qint64 bytesReceived, qint64 bytesTotal)
    {
        /// Refresh timer
        timer.start();
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Download progress, received"
                 << bytesReceived << "bytes out of" << bytesTotal;
    }

public:
    BackendRestConnection::RESTRequestTypes requestType;
    QList<QVariant>                         parameters;
    quint32                                 requestID;  /// This is used to identify the response
//        QDateTime                               timestamp;
    bool                                    pending;
    QNetworkReply                          *reply;
    QTimer                                  timer;
    quint8                                  requestCounter;
};

#endif // BACKENDRESTCONNECTION_H
