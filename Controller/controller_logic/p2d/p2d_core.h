#ifndef P2D_CORE_H
#define P2D_CORE_H

#include <QObject>
#include <QFile>
#include "controllercore.h"

class P2D_Core : public ControllerCore
{
    Q_OBJECT
public:
    P2D_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, BackendRESTConnection *rtlsBackend, QString apID, QObject *parent);

    P2D_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, BackendRESTConnection *rtlsBackend, const QVariantMap &data, QObject *parent);

protected slots:
    void newActions(const QVariant &actionsJSON);
    bool newContent(const QVariant&) {return false;}
    void newTags(const QVariant&) {}
    void saveControllerData() const;
    QVariantMap toMap() const;
    void messageHandler(const MPipeMessage &receivedMsg);
    void setParameters(const QVariantMap &parameters);
    void backendResponseHandler(int serverID, bool ok, quint32 requestID, QVariant responseData = 0);
    void retryRequest(RESTRequest *request);
    void apActionDone(const QString &actionID, bool local);

    void queryForTags();

    void parseNMEA(const QVariantMap &nmea);

    void readIMEI();

    int calculateNMEAChecksum(const QByteArray &data);

private:
    bool isValidNMEA(const QVariantMap &nmea);

    QTimer *m_queryTimer;
    BackendRESTConnection *m_rtlsBackend;
    QList<RESTRequest *> m_rtlsRequests;

//    MPipe_System_NewSession *m_sessionMsg;
//    MPipe_System_OpenRequest *m_requestMsg;
//    MPipe_Query_PutCommand *m_commandMsg;
//    MPipe_Query_PutDialog *m_dialogMsg;
//    MPipe_Query_PutQuery *m_queryMsg;
//    MPipe_Query_PutISFComp *m_isfCompMsg;
//    MPipe_Query_PutISFCall *m_isfCallMsg;
//    MPipe_System_CloseRequest *m_closeRequestMsg;
//    MPipe_System_StartFlood *m_startFloodMsg;

    /// NMEA data
//    QDateTime m_timestampToBackend;
    QString m_timestamp;
    QString m_datestamp;
    QString m_status;
    QString m_latitude;
    QString m_longitude;
//    double m_speedInKnots;
//    double m_course;
    QString m_speedInKnots;
    QString m_course;
    QString m_magneticVariation;
//    int m_checksum;
    QString m_checksum;

    int m_nmeaDataCounter;

    int m_queryInterval;

    int m_queryCounter;     /// Used to count how many times we have failed to send the query
};

#endif // P2D_CORE_H
