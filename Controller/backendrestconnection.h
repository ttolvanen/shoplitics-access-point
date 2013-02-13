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
//#include "actions/action.h"

//#define MAX_PENDING_REQUESTS 5

class RESTRequest;


class BackendRESTConnection : public QObject
{
    Q_OBJECT
public:
    BackendRESTConnection(int serverID, QString serverAddress, int serverPort, QString serverPath, QUrl authServerUrl, QString authClientID, QString authClientSecret, QObject *parent = 0);
    BackendRESTConnection(int serverID, QString serverAddress, int serverPort, QString serverPath, QObject *parent = 0);
    BackendRESTConnection(int serverID, QVariantMap map, QObject *parent = 0);

    enum RESTRequestTypes
    {
        PutAP,

        PutAPParameters,
        GetAPParameters,

        GetAPActionIDList,
        GetAction,
        GetActions,
        DeleteAPActionQueue,
        DeleteAPAction,

        GetDefaultTagParameters,

        PostAPEvent,
        PostTagEvent,
        PostRSSIRecords,

        PutNewTag,
        PutTag,
        PutSCTag,
        PutTagVoltage,
        PutTagRSSIValue,
        GetTagLocation,
        GetAPTags,

        GetRules,
        GetContent,
        GetAllContent,

        PostRTLS,
        PutGPSFix,

        PutAPRevision,
        PutSCAPStatus,

        InvalidType
    };

    QVariantMap toMap() const; /// Used when saving class data to disk

private:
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

signals:

    void response(int serverID, bool ok, quint32 requestID, QVariant responseData = 0);


public slots:

    /// Put new AP
    bool putAP(QString apID, RESTRequest *request = 0);
    /// @obsolete Put AP parameters
    bool putAPParameters(QString apID, const QByteArray &settings, RESTRequest *request = 0);
    /// Get AP parameters
    bool getAPParameters(QString apID, RESTRequest *request = 0);
    /// Get a list of all action IDs for all the tags (in this APs area) from backend
    bool getAPActionIDList(QString apID, RESTRequest *request = 0);
    /// Get an Action with the given ID
    bool getAction(QString apID, const QString &actionID, RESTRequest *request = 0);
    /// Get all Actions for this AP that are newer than the given ActionID
    bool getActions(QString apID, const QString &minActionID, RESTRequest *request = 0);
    /// Get all Actions for this AP
    bool getActions(QString apID, RESTRequest *request = 0);
    /// Delete single Action
    bool deleteAction(QString apID, const QString &actionID, RESTRequest *request = 0);
    /// Get default tag parameters for tags in this AP's area
    bool getDefaultTagParameters(QString apID, RESTRequest *request = 0);
    /// Put AP Alert
//    bool postAPAlert(QString apID/* alert */, RESTRequest *request = 0);
    /// Get AP Meta (?)
//    bool getAPMeta(QString apID, RESTRequest *request = 0);

    bool putNewTag(const QString &tagID, RESTRequest *request);
    bool putTag(const QString &tagID, qint8 rssi, double voltage, RESTRequest *request = 0);
    bool putSCTag(const QString &tagID, qint8 rssi, double voltage, const QString &apID, quint8 currentScreen, quint16 currentRevNum, qint64 unixtime, const QVariantList locations, RESTRequest *request = 0);
    bool putTagVoltage(const QString &tagID, double voltage, RESTRequest *request = 0);
    bool putTagRSSIValue(const QString &tagID, qint8 rssi, RESTRequest *request = 0);
    bool getAPTags(const QString &apID, RESTRequest *request = 0);

    bool getAllContent(QString apID, RESTRequest *request = 0);
    bool getContent(QString apID, quint16 latestSerialNo, RESTRequest *request = 0);

    bool postRTLS(const QString &apID, const QString &tagID, const qint8 rssi, const quint8 voltage, const QVariantMap &RTLSData, RESTRequest *request = 0);
    bool putGPSFix(const QString &apID, const QString &latitude, const QString &longitude, int fix, const QString &timestamp, RESTRequest *request = 0);

    /// Log an event to the backend
//    void postEvent(Event::e_eventCategory category, quint16 errorCode, QString source, QString message, QString explanation);
    bool postAPEvent(const QString &apID, Client::EventType eventType, const QString &message, const QString &details, RESTRequest *request = 0);
    bool postTagEvent(const QString &tagID, const QString &apID, Client::EventType eventType, const QString &message, const QString &details, RESTRequest *request = 0);
    bool postRSSIRecords(const QString &apID, const QVariantList &rssiRecords, RESTRequest *request = 0);
//    void queryBackend();

    bool putAPRevision(const QString &apID, const quint16 latestRevision, RESTRequest *request = 0);
    bool putSCAPStatus(const QString &apID, const QVariantList &aps, const QVariantList &beacons, const quint16 latestRevision, RESTRequest *request = 0);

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
//    void downloadProgress(qint64, qint64);
//    void resetAQRequestStatus();

    /// These are generic REST request functions, they are mainly used to retry previously failed requests
//    bool getRequest(QUrl url, BackendRESTConnection::RESTRequestTypes requestType);
//    bool postRequest(QUrl url, BackendRESTConnection::RESTRequestTypes requestType, const QByteArray &data);
//    bool putRequest(QUrl url, BackendRESTConnection::RESTRequestTypes requestType, const QByteArray &data);
//    bool deleteRequest(QUrl url, BackendRESTConnection::RESTRequestTypes requestType);

//    bool isRequestInList(RESTRequest *request, //QNetworkAccessManager::Operation operation, QUrl url, BackendRESTConnection::RESTRequestTypes requestType, const QByteArray &data,
//                              const QList<RESTRequest*> &requestList);

    bool unCompressResponse(QByteArray &data);
};


class RESTRequest : public QObject
{
    Q_OBJECT
public:
    RESTRequest(int timeout = 20000)
    {
        requestID = 0;
        pending = false;
        timer.setSingleShot(true);
        timer.setInterval(timeout);
        requestCounter = 0;
        reply = NULL;
        QObject::connect(&timer, SIGNAL(timeout()), this, SLOT(timeout()));
    }

    RESTRequest(const QVariantMap map)
    {
        requestID = map.value("RequestID").toUInt();
        requestCounter = map.value("RequestCounter").toUInt();

        if(map.contains("RequestType"))
        {
            requestType = (BackendRESTConnection::RESTRequestTypes)map.value("RequestType").toInt();
        }
        else
        {
            requestType = BackendRESTConnection::InvalidType;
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
    void requestTimedOut(RESTRequest *request);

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
    BackendRESTConnection::RESTRequestTypes requestType;
    QList<QVariant>                         parameters;
    quint32                                 requestID;  /// This is used to identify the response
//        QDateTime                               timestamp;
    bool                                    pending;
    QNetworkReply                          *reply;
    QTimer                                  timer;
    quint8                                  requestCounter;
};

#endif // BACKENDRESTCONNECTION_H
