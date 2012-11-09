#ifndef P2D_CORE_H
#define P2D_CORE_H

#include "controllercore.h"

class P2D_Core : public ControllerCore
{
public:
    P2D_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, QString apID, QObject *parent);

    P2D_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, const QVariantMap &data, QObject *parent);
protected slots:
    void newActions(const QVariant &actionsJSON);
    bool newContent(const QVariant&) {}
    void newTags(const QVariant&) {}
    void saveControllerData() const;
    void messageHandler(const MPipeMessage &receivedMsg);

    void queryForTags();

private:
    QTimer *m_queryTimer;

    MPipe_System_NewSession *m_sessionMsg;
    MPipe_System_OpenRequest *m_requestMsg;
    MPipe_Query_PutCommand *m_commandMsg;
    MPipe_Query_PutDialog *m_dialogMsg;
    MPipe_Query_PutISFComp *m_isfCompMsg;
    MPipe_Query_PutISFCall *m_isfCallMsg;
    MPipe_System_CloseRequest *m_closeRequestMsg;
    MPipe_System_StartFlood *m_startFloodMsg;

    QString m_latestLatitude;
    QString m_latestLongitude;
    bool m_gpsFix;

};

#endif // P2D_CORE_H
