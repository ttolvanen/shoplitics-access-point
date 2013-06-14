#ifndef RTLSCORE_H
#define RTLSCORE_H

#include "controllercore.h"
#include "actions/firmwareactions.h"
#include "actions/isfbaction.h"
#include "actions/apactions.h"
#include "actions/vpnaction.h"
#include "actions/startrssimeasurementaction.h"

class RtlsCore : public ControllerCore
{
    Q_OBJECT
public:
    explicit RtlsCore(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend, QString apID, QObject *parent);
    explicit RtlsCore(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend, const QVariantMap &data, QObject *parent);

protected slots:
    void backendResponseHandler(BackendRestConnection::RestRequestType requestType, QVariant responseData);

    void newActions(const QVariant &actionsJSON);

    void actionHandler();

    void saveControllerData() const;

    QVariantMap toMap() const;

    void messageHandler(const MPipeMessage &receivedMsg);

    QVariantList parseRssiList(const char *data, int rowCount);

    bool setParameters(const QVariantMap &parameters);

    void sendHeartbeat() const;

    /**
     * @brief errorHandler This slot is needed to suppress a warning message when we call m_client->reserveMPipe in the sendHeartbeat method
     */
    void errorHandler(Client::ErrorCode) {}

    void watchdogTimeout();

    void apActionStopped(Action *action);

    bool reportAPStatus();

//    void rssiMeasurementEnded();

private:
    QByteArray m_d0Data;

    QVariantList m_rtlsDataList;

    QTimer *m_heartbeatTimer;   ///< We send a periodical heartbeat message (NULL ALP ACK) to the gateway to reset the HW watchdog
    QTimer *m_watchdog;         ///< A watchdog timer for the gateway
    int m_watchdogTimeoutCount; ///< Used to count how many times has the above timer timed out

    float m_beaconVoltageBase;

//    bool m_rssiMeasurementModeOn;   ///< Used to indicate when the rssiMeasurementMode is on. This affects the parsing of file ID 0xC2
};

#endif // RTLSCORE_H
