#ifndef BACKENDRESTCONNECTION_H
#define BACKENDRESTCONNECTION_H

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
    explicit BackendRESTConnection(QString server, QThread *backendThread, QObject *parent = 0);

private:
    QNetworkAccessManager *m_network;
    QString m_serverAddress;

    enum RESTRequestTypes
    {
        PutAP,

        PutAPSettings,
        GetAPSettings,

        GetAPActionQueue,
        DeleteAPActionQueue,
        DeleteAPAction,

        GetDefaultTagParameters,

        PutAPAlert,
        GetAPMeta,

        PutTagVoltage,
        PutTagRSSIValue,
        GetTagLocation
    };

signals:
//    void logEvent(Event::e_eventCategory, quint16 eventCode, const QString& source, const QString& message, const QString& explanation);
//    void responseToMaster(RESTResponseTypes::type responseType, QVariant responseData);
    void newActionList(QList<Action*>);
    void newActionListJSON(const QVariant &actions);
    void actionDeletedFromBackend(const QString &actionID);

public slots:
    /// Put new AP
    void putAP(quint64 apID);
    /// Put AP settings
    void putAPSettings(quint64 apID, const QByteArray &settings);
    /// Get AP settings
    void getAPSettings(quint64 apID);
    /// Get a list of all actions for all tag from backend
    void getAPActionQueue(quint64 apID);
    /// Delete single Action
    void deleteAPAction(quint64 apID, QString actionID);
    /// Delete all AP Actions
    void deleteAPActionQueue(quint64 apID);
    /// Get default tag parameters for tags in this AP's area
    void getDefaultTagParameters(quint64 apID);
    /// Put AP Alert
    void putAPAlert(quint64 apID/* alert */);
    /// Get AP Meta (?)
    void getAPMeta(quint64 apID);

    void putTagVoltage(quint64 tagID, quint8 voltage);
    void putTagRSSIValue(quint64 tagID, quint8 rssi);
    void getTagLocation(quint64 tagID);
    //Action done
//    void putActionDone(quint16, quint32);
    //Get image
//    void getImage(quint16);
    //Log event
//    void postEvent(Event::e_eventCategory category, quint16 errorCode, QString source, QString message, QString explanation);

private slots:
    void requestFinished(QNetworkReply *reply);
    void authenticationRequiredError(QNetworkReply *reply, QAuthenticator *authenticator);

};

#endif // BACKENDRESTCONNECTION_H
