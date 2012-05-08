#ifndef BACKENDRESTCONNECTION_H
#define BACKENDRESTCONNECTION_H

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
#include "action.h"

class BackendRESTConnection : public QObject
{
    Q_OBJECT
public:
    explicit BackendRESTConnection(QString server, /*QThread *backendThread,*/ QObject *parent = 0);

private:
    QNetworkAccessManager *m_network;
    QString m_serverAddress;

    QString m_token;
//    QString m_header;

//    QString m_tokenEpochStamp;
    QDateTime m_tokenTimeStamp;
    /// Used to check if there is already a pending token request
    bool m_tokenRequestPending;

    enum RESTRequestTypes
    {
        PutAP,

        PutAPSettings,
        GetAPSettings,

        GetAPActionQueue,
        DeleteAPActionQueue,
        DeleteAPAction,

        GetDefaultTagParameters,

        PostAPAlert,
        GetAPMeta,

        PutNewTag,
        PutTag,
        PutTagVoltage,
        PutTagRSSIValue,
        GetTagLocation
    };


    /// Prepares a QNetworkRequest object for a request
    bool newRequest(QNetworkRequest &request, QUrl url);
    /// Used to check if a REST request was successful
    bool isReplyOK(QNetworkReply *reply, QNetworkAccessManager::Operation operation);

signals:
//    void logEvent(Event::e_eventCategory, quint16 eventCode, const QString& source, const QString& message, const QString& explanation);
    void newActionList(QList<Action*>);
//    void newActionListJSON(const QVariant &actions);
    void actionDeletedFromBackend(const QString &actionID);
    void deleteActionFailed(const QString &actionID);

    void defaultTagParameters(QHash<QString, QHash<int, QByteArray> >*);



//    void tokenReady();

public slots:
    /// Token fetching functions
    void requestToken();
    void receivedToken();


    /// Put new AP
    bool putAP(quint64 apID);
    /// Put AP settings
    bool putAPSettings(quint64 apID, const QByteArray &settings);
    /// Get AP settings
    bool getAPSettings(quint64 apID);
    /// Get a list of all actions for all the tags (in this APs area) from backend
    bool getAPActionQueue(quint64 apID);
    /// Delete single Action
    bool deleteAPAction(quint64 apID, const QString &actionID);
    /// Delete all AP Actions
//    bool deleteAPActionQueue(quint64 apID);
    /// Get default tag parameters for tags in this AP's area
    bool getDefaultTagParameters(quint64 apID);
    /// Put AP Alert
    bool postAPAlert(quint64 apID/* alert */);
    /// Get AP Meta (?)
    bool getAPMeta(quint64 apID);

    bool putNewTag(quint64 tagID);
    bool putTag(quint64 tagID, quint8 rssi, float voltage);
    bool putTagVoltage(quint64 tagID, float voltage);
    bool putTagRSSIValue(quint64 tagID, quint8 rssi);
    bool getTagLocation(quint64 tagID);

//    ///Log event to backend
//    void postEvent(Event::e_eventCategory category, quint16 errorCode, QString source, QString message, QString explanation);

private slots:
    void getRequestFinished();
    void putRequestFinished();
    void postRequestFinished();
    void deleteRequestFinished();
    void authenticationRequiredError(QNetworkReply *reply, QAuthenticator *authenticator);

};

#endif // BACKENDRESTCONNECTION_H
