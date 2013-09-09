#ifndef P2D_CORE_H
#define P2D_CORE_H

#include <QObject>
#include <QFile>
#include "controllercore.h"
#include "beeper.h"

class P2D_Core : public ControllerCore
{
    Q_OBJECT
public:
    P2D_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend, BackendRestConnection *rtlsBackend, QString apID, QObject *parent);

    P2D_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend, BackendRestConnection *rtlsBackend, const QVariantMap &data, QObject *parent);

protected slots:
    void newActions(const QVariant &actionsJSON);
//    bool newContent(const QVariant&) {return false;}
//    void newTags(const QVariant&) {}
    void saveControllerData() const;
    QVariantMap toMap() const;
    void messageHandler(const MPipeMessage &receivedMsg);
    bool setParameters(const QVariantMap &parameters);
    void backendResponseHandler(int serverID, bool ok, quint32 requestID, QVariant responseData = 0);
    void retryRequest(RestRequest *request);
//    void apActionDone(const QString &actionID, bool local);

    void queryForTags();

    void parseNMEA(const QVariantMap &nmea);

    int calculateNMEAChecksum(const QByteArray &data);

private:
    enum OperationMode
    {
        NormalMode = 0,
        SeekerMode
    };

    bool isValidNMEA(const QVariantMap &nmea);

    QTimer *m_queryTimer;
    BackendRestConnection *m_rtlsBackend;
    QList<RestRequest *> m_rtlsRequests;

    /// NMEA data
    QString m_timestamp;
    QString m_datestamp;
    QString m_status;
    QString m_latitude;
    QString m_longitude;
    QString m_speedInKnots;
    QString m_course;
    QString m_magneticVariation;
    QString m_checksum;

    int m_nmeaDataCounter;

    int m_queryInterval;

    int m_queryCounter;     /// Used to count how many times we have failed to send the query

    Beeper *m_beeper;
    OperationMode m_mode;
};

#endif // P2D_CORE_H
