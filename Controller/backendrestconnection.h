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
#include "crc32.h"
#include "common.h"

#define HTTP_REQUEST_COMPRESS

class RestRequest;

class BackendRestConnection : public QObject
{
    Q_OBJECT
public:
    BackendRestConnection(QString serverAddress, int serverPort, QString serverPath, QUrl authServerUrl, QString authClientID, QString authClientSecret, QObject *parent = 0);
    BackendRestConnection(QString serverAddress, int serverPort, QString serverPath, QObject *parent = 0);
    BackendRestConnection(QVariantMap map, QObject *parent = 0);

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
        PostBeaconRssiMeasurementResults,

        /// This is for ecoSign(?)
        GetApTags,

        /// This is used only in p2d
        PutGPSFix,

        InvalidType
    };

    QVariantMap toMap() const; ///< Used when saving class data to disk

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
    bool postRtls(const QString &tagID, const qint8 rssi, const quint8 voltage, const QVariantMap &RTLSData);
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

    QQueue<RestRequest *> m_requestQueue;
    /// Contains all the running RestRequests
    QList<RestRequest *> m_runningRequestsList;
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
    RestRequest(QNetworkAccessManager::Operation operation, BackendRestConnection::RestRequestType requestType, const QUrl &url, const QByteArray &requestData)
    {
        m_requestCounter = 0;
        m_operation = operation;
        m_requestType = requestType;
        m_url = url;
#ifdef HTTP_REQUEST_COMPRESS
        m_data = qCompress(requestData);
        if(m_data.length() >= requestData.length())
        {
            m_data = requestData;
            m_dataCompression = false;
        }
        else
        {
            m_dataCompression = true;
        }
//        m_data = qCompress(requestData).mid(4); ///< Compress data & remove unstandard Qt header
//        /// Check if the result is bigger than the original, in which case just use the original uncompressed data
//        if(m_data.length() + 12 >= requestData.length())
//        {
//            m_data = requestData;
//            m_dataCompression = false;
//        }
//        else
//        {
//            Client::zlibToGzip(m_data, CRC32::calculateCRC32(requestData), requestData.length()); ///< Convert from zlib to gzip
//            m_dataCompression = true;
//        }
#else
        m_data = requestData;
        m_dataCompression = false;
#endif
        m_bypassRequestCountCheck = false;
    }

    RestRequest(QNetworkAccessManager::Operation operation, BackendRestConnection::RestRequestType requestType, const QUrl &url, const QByteArray &requestData, bool bypassRequestCountCheck)
    {
        m_requestCounter = 0;
        m_operation = operation;
        m_requestType = requestType;
        m_url = url;
#ifdef HTTP_REQUEST_COMPRESS
        m_data = qCompress(requestData);
        if(m_data.length() >= requestData.length())
        {
            m_data = requestData;
            m_dataCompression = false;
        }
        else
        {
            m_dataCompression = true;
        }
//        m_data = qCompress(requestData).mid(4); ///< Compress data & remove unstandard Qt header
//        /// Check if the result is bigger than the original, in which case just use the original uncompressed data
//        if(m_data.length() + 12 >= requestData.length())
//        {
//            m_data = requestData;
//            m_dataCompression = false;
//        }
//        else
//        {
//            Client::zlibToGzip(m_data, CRC32::calculateCRC32(requestData), requestData.length()); ///< Convert from zlib to gzip
//            m_dataCompression = true;
//        }
#else
        m_data = requestData;
        m_dataCompression = false;
#endif
        m_bypassRequestCountCheck = bypassRequestCountCheck;
    }


    RestRequest(QNetworkAccessManager::Operation operation, BackendRestConnection::RestRequestType requestType, const QUrl &url)
    {
        m_requestCounter = 0;
        m_operation = operation;
        m_requestType = requestType;
        m_url = url;
        m_bypassRequestCountCheck = false;
        m_dataCompression = false;
    }

    RestRequest(QNetworkAccessManager::Operation operation, BackendRestConnection::RestRequestType requestType, const QUrl &url, bool bypassRequestCountCheck)
    {
        m_requestCounter = 0;
        m_operation = operation;
        m_requestType = requestType;
        m_url = url;
        m_bypassRequestCountCheck = bypassRequestCountCheck;
        m_dataCompression = false;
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
        m_data = map.value("RequestData").toByteArray();
        m_url = map.value("Url").toString();
        m_metaData = map.value("MetaData");
        m_bypassRequestCountCheck = map.value("BypassRequestCountCheck").toBool();
        m_dataCompression = map.value("DataCompression").toBool();
    }

    QVariantMap toMap() const
    {
        QVariantMap map;
        map.insert("RequestCounter", m_requestCounter);
        map.insert("RequestType", m_requestType);
        map.insert("Operation", m_operation);
        map.insert("RequestData", m_data);
        map.insert("Url", m_url);
        map.insert("MetaData", m_metaData);
        map.insert("BypassRequestCountCheck", m_bypassRequestCountCheck);
        map.insert("DataCompression", m_dataCompression);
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

    const QByteArray data() const
    {
#ifdef HTTP_REQUEST_COMPRESS
        if(m_dataCompression)
        {
            /// Return just the data, without the qt & zlib headers & footer
            return m_data.mid(6, m_data.length() - 4);
        }
        else
        {
            return m_data;
        }
#else
        return m_data;
#endif
    }

    const QByteArray uncompressedData() const
    {
        if(!m_dataCompression) return m_data;
        else
        {
            return qUncompress(m_data);
        }
    }

    void setData(const QByteArray &requestData)
    {
#ifdef HTTP_REQUEST_COMPRESS
        m_data = qCompress(requestData);
        if(m_data.length() >= requestData.length())
        {
            m_data = requestData;
            m_dataCompression = false;
        }
        else
        {
            m_dataCompression = true;
        }

//        m_data = qCompress(data).mid(4); ///< Compress data & remove unstandard Qt header
//        /// Check if the result is bigger than the original, in which case just use the original uncompressed data
//        if(m_data.length() + 12 >= data.length())
//        {
//            m_data = data;
//            m_dataCompression = false;
//        }
//        else
//        {
//            Client::zlibToGzip(m_data, CRC32::calculateCRC32(requestData), requestData.length()); ///< Convert from zlib to gzip
//            m_dataCompression = true;
//        }
#else
        m_data = requestData;
        m_dataCompression = false;
#endif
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

    bool dataCompression() const
    {
        return m_dataCompression;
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

    void timeout()
    {
        m_reply->abort();
    }

private:
    BackendRestConnection::RestRequestType  m_requestType;
    QNetworkAccessManager::Operation        m_operation;

    /// The (possible) request data is stored in this QByteArray.
    /// If HTTP_REQUEST_COMPRESS is defined this data is automatically compressed when set, either in the constructor or in the setData method,
    /// and the m_dataCompression variable is set to true.
    /// The compressed data is stored in the format returned by qCompress and when the data getter method is called it returns just the DEFLATE
    /// compressed data without the header & footer
    /// If the compressed data is larger than the original data then the original data is stored in this variable instead and m_dataCompression is set to false
    QByteArray                              m_data;
//        QDateTime                               timestamp;
    QUrl                                    m_url;
    QPointer<QNetworkReply>                 m_reply;
    quint8                                  m_requestCounter;
    QPointer<QTimer>                        m_timer;
    QVariant                                m_metaData;     ///< Used to store important request specific data that is needed when handling the response. (A bit of a hack maybe, but it's works at least until I figure out a better way.)
    bool                                    m_bypassRequestCountCheck;
    /// When HTTP_REQUEST_COMPRESS is defined this variable is the used to indicate if the data in the m_data variable is actually compressed or not
    bool                                    m_dataCompression;
};

#endif // BACKENDRESTCONNECTION_H
