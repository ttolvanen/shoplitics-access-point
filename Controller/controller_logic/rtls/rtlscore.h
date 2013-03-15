#ifndef RTLSCORE_H
#define RTLSCORE_H

#include "controllercore.h"

class RtlsCore : public ControllerCore
{
    Q_OBJECT
public:
    explicit RtlsCore(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend, QString apID, QObject *parent);
    explicit RtlsCore(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client,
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

private:
    QByteArray m_d0Data;
};

#endif // RTLSCORE_H
