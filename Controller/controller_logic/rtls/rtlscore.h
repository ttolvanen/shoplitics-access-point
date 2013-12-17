#ifndef RTLSCORE_H
#define RTLSCORE_H

#include "controller_conf.h"
#include "controllercore.h"
#include "actions/firmwareactions.h"
#include "actions/isfbaction.h"
#include "actions/apactions.h"
#include "actions/vpnaction.h"
#include "actions/beaconrssimeasurementaction.h"
#include "beacon.h"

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

    QVariantList parseApRssiList(const char *data, int rowCount);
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

    bool sendB2BMeasurementDataToBackend();

    void checkRadioOnOffTimes();

signals:
    void status(QList<Beacon*> &heardBeacons, int apHeardTagCount);
    void gatewayParameters(const QByteArray &gatewayParameterFile);

private:
    QByteArray m_d0Data;

    QVariantList m_rtlsDataList;
    QVariantList m_b2bMeasurementData;

    QTimer *m_heartbeatTimer;   ///< We send a periodical heartbeat message (NULL ALP ACK) to the gateway to reset the HW watchdog
    QTimer *m_watchdog;         ///< A watchdog timer for the gateway
    int m_watchdogTimeoutCount; ///< Used to count how many times has the above timer has timed out

    float m_deviceVoltageBase;

    /// Used to indicate how long we wait for B2B RSSI measurement messages until we send them all to the backend
    /// The timeout value is calculated from the parameters from the StartRssiMeasurementActions received from the backend
    QTimer *m_b2bMeasurementTimer;

    /// The status of the radio
    bool m_radioPowerDown;
    /// The turn on/off times for the radio
    QTime m_radioOnTime;
    QTime m_radioOffTime;

    /// Used to check when to send request status data to backend
    int m_backendStatusCounter;
};

#endif // RTLSCORE_H
