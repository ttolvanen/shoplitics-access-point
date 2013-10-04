#ifndef BACKENDRESTCONNECTION_H
#define BACKENDRESTCONNECTION_H

#include "controller_conf.h"
#include <QSslConfiguration>
#include <QObject>
#include <QDebug>
#include <QFile>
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

#define HTTP_REQUEST_COMPRESS

class RestRequest;

class BackendRestConnection : public QObject
{
    Q_OBJECT
public:
    BackendRestConnection(QString serverAddress, int serverPort, QString serverPath, QUrl authServerUrl, QString authClientID, QString authClientSecret, QObject *parent = 0);
    BackendRestConnection(QString serverAddress, int serverPort, QString serverPath, QObject *parent = 0);
    BackendRestConnection(const QVariantMap &map, QObject *parent = 0);
    ~BackendRestConnection();

    enum RestRequestType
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

        PostRtls,
        PostP2D,
        PostBeaconRssiMeasurementResults,

        /// This is for ecoSign(?)
        GetApTags,

        /// This is used only in p2d
        PutGPSFix,

        InvalidType
    };

    QVariantMap toMap(); ///< Used when saving class data to disk

    void setApId(const QString &apId)
    {
        m_apId = apId.toUpper();
    }

//    QString apId() const
//    {
//        return m_apId;
//    }

    void setbackendQueryIntervalPointer(int *pInterval)
    {
        m_actionQueryInterval = pInterval;
    }


    int maxRunningRequests() const
    {
        return m_maxRunningRequests;
    }

    int maxPendingRequests() const
    {
        return m_maxPendingBackendRequests;
    }

    int pendingRequestCount() const
    {
        return m_requestQueue.size();
    }

signals:
    void response(BackendRestConnection::RestRequestType requestType, QVariant responseData = 0);

    void status(const QList<RestRequest *> &pendingRequests, const QList<RestRequest*> &runningRequests);

    void rawOutput(const QString &output) const;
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

    bool postRtls(QVariantList &rtlsData);
    bool postBeaconRssiMeasurementResults(QVariantList &rssiData);

    /// Obsolete ecoSign request
    bool getApTags();

    /// P2D requests
    bool postP2D(const QString &tagID, const qint8 rssi, const int voltage, const QVariantMap &RTLSData);
    bool putGpsFix(const QString &latitude, const QString &longitude, int fix, const QString &timestamp);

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

    void setMinBackendQueryInterval(const int interval)
    {
        m_requestTimer->setInterval(interval);
    }

private slots:
    /// This method backs up all the running and pending requests in case the AP/Controller restarts
    void backupRequests();
    /// This method loads all requests from the backup file that is written by the above backupRequests method
    void loadBackedUpRequests();
    /// This method writes all requests in the m_requestCacheList to disk
    void cacheRequests();
    /// This method reads the request cache file on the disk and adds as many requests to the m_requestQueue as it can
    bool loadCachedRequestsFromDisk();

    void enqueueRequest(RestRequest *request);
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

private:
    /// Pointer to the ControllerCore m_backendQueryInterval variable used (only) when a GetAction(s) request has failed
    /// It's used to check if we should manually retry the request or let the timer in the Core class handle the retrying
    /// A hack, yes, but this was the simplest way to do this :/
    int *m_actionQueryInterval;

    QString m_apId;

    QTimer *m_requestTimer;     /// Used to periodically send rest requests

    QNetworkAccessManager *m_network;
    QString m_serverAddress;
    QString m_serverPath;
    int m_serverPort;

    /// Used to disable/enable OAuth
    bool m_useOAuth;
    QByteArray m_token;
    QDateTime m_tokenTimeStamp;
    /// Used to check if there is already a pending token request
    bool m_tokenRequestPending;

    int m_maxRunningRequests;

    QUrl m_authServerUrl;
    QString m_authClientID;
    QString m_authClientSecret;

    /// Contains all pending RestRequests
    QQueue<RestRequest *> m_requestQueue;
    /// Contains all the running RestRequests
    QList<RestRequest *> m_runningRequestsList;
    /// We start to add RestRequest to this list when the m_requestQueue is full
    /// And when this list is filled we save it to disk
    QQueue<RestRequest *> m_requestCacheList;
    /// Request cache file
    QFile m_requestCache;
    /// The maximum amount of backend requests allowed in the m_requestQueue
    int m_maxPendingBackendRequests;
    int m_restRequestTimeout;
    int m_maxRequestTries;

    /// Prepares a QNetworkRequest object for a request
    bool newRequest(QNetworkRequest &request, QUrl url, bool bypassRequestCountCheck);
    /// Used to check if a REST request was successful
    bool isReplyOK(QNetworkReply *reply, QNetworkAccessManager::Operation operation);

    QString urlBase()
    {
        return m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/accesspoint/" + m_apId;
    }

    QDateTime m_lastRequestSent;
    int m_minAllowedRequestInterval;    ///< This is the time in seconds when we should send a Controller status log to backend if no requests have been sent

};

/**
 * @brief The RestRequest class represents a single request to the backend REST interface
 * @todo This class should probably be inherited from the QNetworkRequest (or -Reply?) object in the future, because they share many parameters (like the url)
 */
class RestRequest : public QObject
{
    Q_OBJECT
public:
    RestRequest(QNetworkAccessManager::Operation operation, BackendRestConnection::RestRequestType requestType, const QUrl &url, const QVariant &requestData)
    {
        m_requestCounter = 0;
        m_operation = operation;
        m_requestType = requestType;
        m_url = url;
        m_data = requestData;
        m_bypassRequestCountCheck = false;
    }

    RestRequest(QNetworkAccessManager::Operation operation, BackendRestConnection::RestRequestType requestType, const QUrl &url, const QVariant &requestData, bool bypassRequestCountCheck)
    {
        m_requestCounter = 0;
        m_operation = operation;
        m_requestType = requestType;
        m_url = url;
        m_data = requestData;
        m_bypassRequestCountCheck = bypassRequestCountCheck;
    }


    RestRequest(QNetworkAccessManager::Operation operation, BackendRestConnection::RestRequestType requestType, const QUrl &url)
    {
        m_requestCounter = 0;
        m_operation = operation;
        m_requestType = requestType;
        m_url = url;
        m_bypassRequestCountCheck = false;
    }

    RestRequest(QNetworkAccessManager::Operation operation, BackendRestConnection::RestRequestType requestType, const QUrl &url, bool bypassRequestCountCheck)
    {
        m_requestCounter = 0;
        m_operation = operation;
        m_requestType = requestType;
        m_url = url;
        m_bypassRequestCountCheck = bypassRequestCountCheck;
    }

    RestRequest(const QVariantMap map)
    {
        m_requestCounter = map.value("RequestCounter").toUInt();

        if(map.contains("RequestType"))
        {
            m_requestType = static_cast<BackendRestConnection::RestRequestType>(map.value("RequestType").toInt());
        }
        else
        {
            m_requestType = BackendRestConnection::InvalidType;
        }

        m_operation = static_cast<QNetworkAccessManager::Operation>(map.value("Operation").toInt());
        m_data = map.value("RequestData");
        ///// If there is request data saved, it's compressed
        //if(!map.value("RequestData").toByteArray().isEmpty())
        //{
            //QJson::Parser parser;
            //m_data = parser.parse(qUncompress(QByteArray::fromBase64(map.value("RequestData").toByteArray())));
////            m_data = parser.parse(qUncompress(map.value("RequestData").toByteArray()));
        //}
        m_url = map.value("Url").toString();
        m_metaData = map.value("MetaData");
        m_bypassRequestCountCheck = map.value("BypassRequestCountCheck").toBool();
    }

    QVariantMap toMap() const
    {
        QVariantMap map;
        map.insert("RequestCounter", m_requestCounter);
        map.insert("RequestType", m_requestType);
        map.insert("Operation", m_operation);
        map.insert("RequestData", m_data);
        ///// Compress the data to save disk space
        //if(m_data.isValid())    ///< Check if there is any data
        //{
            //QJson::Serializer serializer;
////            map.insert("RequestData", m_data);
            //map.insert("RequestData", qCompress(serializer.serialize(m_data)).toBase64());
////            map.insert("RequestData", qCompress(serializer.serialize(m_data)));
        //}
        //else
        //{
            //map.insert("RequestData", QVariant());
        //}
        map.insert("Url", m_url);
        map.insert("MetaData", m_metaData);
        map.insert("BypassRequestCountCheck", m_bypassRequestCountCheck);
        return map;
    }

    void setMetaData(const QVariant &data)
    {
        m_metaData = data;
    }

    QVariant metaData() const
    {
        return m_metaData;
    }

    QNetworkAccessManager::Operation operation() const
    {
        return m_operation;
    }

    BackendRestConnection::RestRequestType type() const
    {
        return m_requestType;
    }

    const QUrl url() const
    {
        return m_url;
    }

    QVariant rawData() const
    {
        return m_data;
    }

    QByteArray data() const
    {
        /// Serialize data to a QByteArray
        QJson::Serializer serializer;
        QByteArray temp = serializer.serialize(m_data);
        return temp;
    }

    QByteArray compressedData(bool *compressed) const
    {
        /// Serialize data to a QByteArray
        QJson::Serializer serializer;
        QByteArray temp = serializer.serialize(m_data);

        QByteArray compData = qCompress(temp).mid(6, temp.length() - 4); ///< Compress data and remove the qt & zlib headers & footer
        /// Check if the result is bigger than the original, in which case just return the original uncompressed data
        if(compData.length() >= temp.length())
        {
            *compressed = false;
            return temp;
        }
        else
        {
            *compressed = true;
            return compData;
        }
    }

    void setData(const QVariant &requestData)
    {
        m_data = requestData;
    }

    bool bypassRequestCountCheck() const
    {
        return m_bypassRequestCountCheck;
    }

    void attachTimer(QTimer *timer)
    {
        delete m_timer;
        m_timer = timer;
        m_timer->setParent(this);
        QObject::connect(m_timer, SIGNAL(timeout()), this, SLOT(timeout()));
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

    void attachQNetworkReply(QNetworkReply *reply)
    {
        if(m_reply)
        {
            if(m_reply->isRunning()) m_reply->abort();
            m_reply->deleteLater();     ///< Do we have to call deleteLater here or can we just delete the QNetworkReply?
        }

        m_reply = reply;
    }

    QNetworkReply *qNetworkReply() const
    {
        return m_reply;
    }

    void incrementRequestCount()
    {
        m_requestCounter++;
    }

    quint8 requestCount() const
    {
        return m_requestCounter;
    }

    QString requestTypeToString() const
    {
        switch(m_requestType)
        {
            case BackendRestConnection::GetAPActions:
                return QString("Get AP Actions");

            case BackendRestConnection::GetAllAPActions:
                return QString("Get All AP Actions");

            case BackendRestConnection::DeleteAPAction:
                return QString("Delete Action");

            case BackendRestConnection::GetContent:
                return QString("Get Content");

            case BackendRestConnection::GetAllContent:
                return QString("Get All Content");

            case BackendRestConnection::PostRssiRecords:
                return QString("Post Rssi Records");

            case BackendRestConnection::PutTagStatus:
                return QString("Put Tag Status");

            case BackendRestConnection::PostTagEvent:
                return QString("Post Tag Event");

            case BackendRestConnection::GetAp:
                return QString("Get AP Parameters");

            case BackendRestConnection::PostApEvent:
                return QString("Post AP Event");

            case BackendRestConnection::PutApStatus:
                return QString("Put AP Status");

            case BackendRestConnection::PostRtls:
                return QString("Post Rtls Message");

            case BackendRestConnection::PostBeaconRssiMeasurementResults:
                return QString("Post Beacon Rssi Measurement Results");

            case BackendRestConnection::GetApTags:
                return QString("Get AP Tags");

            case BackendRestConnection::PutGPSFix:
                return QString("Put GPS Fix");

            case BackendRestConnection::InvalidType:
            default:
                return QString("Invalid/Unknown type");
        }
    }

private slots:
    void downloadProgress(qint64 bytesReceived, qint64 bytesTotal)
    {
        /// Refresh timer
        if(m_timer)
        {
            m_timer->start();
        }
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Download progress, received"
//                 << bytesReceived << "bytes out of" << bytesTotal;
        emit rawOutput("Download progress, received " + QString::number(bytesReceived) + " bytes out of " + QString::number(bytesTotal));
    }

    void uploadProgress(qint64 bytesSent, qint64 bytesTotal)
    {
        /// Refresh timer
        if(m_timer)
        {
            m_timer->start();
        }
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Upload progress, sent"
//                 << bytesSent << "bytes out of" << bytesTotal;
        emit rawOutput("Upload progress, sent " + QString::number(bytesSent) + " bytes out of " + QString::number(bytesTotal));
    }

    void timeout()
    {
        m_reply->abort();
    }

signals:
    void rawOutput(const QString &output) const;

private:
    BackendRestConnection::RestRequestType  m_requestType;
    QNetworkAccessManager::Operation        m_operation;

    /// The (possible) request data is stored in this QVariant
    QVariant                                m_data;
//    QByteArray                              m_data;
//        QDateTime                               timestamp;
    QUrl                                    m_url;
    QPointer<QNetworkReply>                 m_reply;
    quint8                                  m_requestCounter;
    QPointer<QTimer>                        m_timer;
    QVariant                                m_metaData;     ///< Used to store important request specific data that is needed when handling the response. (A bit of a hack maybe, but it's works at least until I figure out a better way.)
    bool                                    m_bypassRequestCountCheck;
};

#endif // BACKENDRESTCONNECTION_H
