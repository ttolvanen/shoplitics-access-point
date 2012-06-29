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
#include <parser.h>
#include <serializer.h>
#include "actions/action.h"

//#define BACKEND_QUERY_TIMEOUT   10000

class Action;

class BackendRESTConnection : public QObject
{
    Q_OBJECT
public:
    explicit BackendRESTConnection(QString server, quint64 apID,/*QThread *backendThread,*/ QObject *parent = 0);

    enum RESTRequestTypes
    {
        PutAP,

        PutAPSettings,
        GetAPSettings,

        GetAPActionIDList,
        GetAction,
        GetActions,
        DeleteAPActionQueue,
        DeleteAPAction,

        GetDefaultTagParameters,

        PostAPAlert,
        GetAPMeta,

        PutNewTag,
        PutTag,
        PutTagVoltage,
        PutTagRSSIValue,
        GetTagLocation,

        GetRules,
        GetContent
    };

    struct RESTRequest
    {
//        enum RequestState
//        {
//            failed  = 0,
//            pending = 1
//        };

        BackendRESTConnection::RESTRequestTypes requestType;
        QList<QVariant>                         parameters;
        quint32                                 requestID;  /// This is used to identify the response
        QDateTime                               timestamp;
        bool                                    pending;
    };

private:
    quint32 m_requestID;

    QNetworkAccessManager *m_network;
    QString m_serverAddress;

//    QNetworkReply *m_aqReply;
//    int m_backendTimeoutCounter;
//    bool m_aqRequestPending;

    QString m_token;
//    QString m_header;

//    QString m_tokenEpochStamp;
    QDateTime m_tokenTimeStamp;
    /// Used to check if there is already a pending token request
    bool m_tokenRequestPending;

    /// Used to time backend queries (deleting done jobs & getting new ones etc.)
//    QTimer *m_backendTimer;
    /// Used to store id's of done Actions that we failed to delete from the backend.
//    QList<QString> m_doneActionsList;

//    quint64 m_apID;




    /// Prepares a QNetworkRequest object for a request
    bool newRequest(QNetworkRequest &request, QUrl url);
    /// Used to check if a REST request was successful
    bool isReplyOK(QNetworkReply *reply, QNetworkAccessManager::Operation operation);

//    struct RESTRequest
//    {
//        QUrl                                    url;
//        BackendRESTConnection::RESTRequestTypes requestType;
//        QNetworkAccessManager::Operation        operation;
//        QList<QVariant>                         parameters;
////        QByteArray                              data;
////        quint64                                 id;
//    };

//    QList<RESTRequest*> m_failedRequests;
//    QList<RESTRequest*> m_pendingRequests;

signals:
//    void logEvent(Event::e_eventCategory, quint16 eventCode, const QString& source, const QString& message, const QString& explanation);
//    void newActionList(QList<Action*>);
//    void newActionListJSON(const QVariant &actions);
//    void newActionJSON(const QVariant &action);
//    void newActionIDList(const QMap<QString, QString> &actionIDs);
//    void actionDeletedFromBackend(const QString &actionID);
//    void deleteActionFailed(const QString &actionID);

//    void defaultTagParameters(QHash<QString, QHash<int, QByteArray> >*);

//    void newContent(QVariant data);
//    void newRules(QVariant data);

    void response(bool ok, quint32 requestID, QVariant responseData = 0);

//    void tokenReady();

public slots:
    /// Token fetching functions
    void requestToken(bool force = false);
    void receivedToken();

//    /// Start backend query timer
//    void startBackendTimer(int timeout = BACKEND_QUERY_TIMEOUT);

    /// Put new AP
    RESTRequest *putAP(quint64 apID);
    /// Put AP settings
    RESTRequest *putAPSettings(quint64 apID, const QByteArray &settings);
    /// Get AP settings
    RESTRequest *getAPSettings(quint64 apID);
    /// Get a list of all action IDs for all the tags (in this APs area) from backend
    RESTRequest *getAPActionIDList(quint64 apID);
    /// Get an Action with the given ID
    RESTRequest *getAction(quint64 apID, const QString &actionID);
    /// Get all Actions for this AP that are newer than the given ActionID
    RESTRequest *getActions(quint64 apID, const QString &minActionID);
    /// Delete single Action
    RESTRequest *deleteAction(quint64 apID, const QString &actionID);
//    bool deleteAPAction(const QString &actionID);   /// @todo Should we remove the apID parameter from all requets functions and let thsi class only access this AP's stuff in the BE
    /// Delete all AP Actions
//    bool deleteAPActionQueue(quint64 apID);
    /// Get default tag parameters for tags in this AP's area
    RESTRequest *getDefaultTagParameters(quint64 apID);
    /// Put AP Alert
    RESTRequest *postAPAlert(quint64 apID/* alert */);
    /// Get AP Meta (?)
    RESTRequest *getAPMeta(quint64 apID);

    RESTRequest *putNewTag(quint64 tagID);
    RESTRequest *putTag(quint64 tagID, qint8 rssi, float voltage);
    RESTRequest *putTagVoltage(quint64 tagID, float voltage);
    RESTRequest *putTagRSSIValue(quint64 tagID, qint8 rssi);
//    RESTRequest *getTagLocation(quint64 tagID);

    RESTRequest *getContent(quint64 apID);
    RESTRequest *getContent(quint64 apID, quint16 latestSerialNo);
//    RESTRequest getRules(quint64 apID);


//    ///Log event to backend
//    void postEvent(Event::e_eventCategory category, quint16 errorCode, QString source, QString message, QString explanation);

    void queryBackend();

private slots:
    void getRequestFinished();
    void putRequestFinished();
    void postRequestFinished();
    void deleteRequestFinished();
    void authenticationRequiredError(QNetworkReply *reply, QAuthenticator *authenticator);
    void requestError(QNetworkReply::NetworkError error);
    void requestSslError(QList<QSslError> errorList);
    void downloadProgress(qint64, qint64);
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

#endif // BACKENDRESTCONNECTION_H
