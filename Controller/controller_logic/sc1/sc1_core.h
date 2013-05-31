#ifndef SC1_CONTROLLERLOGIC_H
#define SC1_CONTROLLERLOGIC_H

#include <QObject>
#include "controllercore.h"
#include "actions/firmwareactions.h"
#include "actions/isfbaction.h"
#include "actions/contentactions.h"
#include "actions/beaconactions.h"
#include "actions/apactions.h"
#include "sc1/contentlist.h"
#include "sc1/dash7communicationstatemachine.h"
#include "sc1/applicationstatemachine.h"
#include "sc1/outdateddevices.h"

class DASH7CommunicationStateMachine;
class ApplicationStateMachine;

class SC1_Core : public ControllerCore
{
    Q_OBJECT
public:
    explicit SC1_Core(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend, QString apID, QObject *parent = 0);

    explicit SC1_Core(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend, const QVariantMap &data, QObject *parent = 0);

    enum ATTCommand
    {
        ShowScreenCommand   = 0x01,
        LeaveSync           = 0x02,
        GotoTestMode        = 0x03,
        SkipRevisionCommand = 0x04,
        ResetTagCommand     = 0x05,

        NoCommand           = 0xFF
    };

public slots:
    bool writeSync(bool tagListen, bool beaconListen, quint16 revision);
    bool writeATT(quint16 revnum, quint8 packetCount, ATTCommand command, const QList<QPair<QString, quint16> > &data);
    bool writeATT(quint16 revnum, quint8 packetCount, ATTCommand command, const QList<QString> &data);
    bool writeATT(quint16 revnum, quint8 packetCount, ATTCommand command);
    bool writeContentToSend(const QList<ContentPacket> &data);

    quint8 maxPacketCount() const { return m_maxPacketsPerCycle; }

    /// Used to save program data to disk
    void saveControllerData() const;

protected slots:
    /// Handles messages sent from Client (mostly AoF & TX Done messages)
    void messageHandler(const MPipeMessage &receivedMsg);

    virtual void newActions(const QVariant &actionsJSON);

    virtual bool newContent(const QVariant &content);

    virtual bool setParameters(const QVariantMap &parameters);

    void backendResponseHandler(BackendRestConnection::RestRequestType requestType, QVariant responseData);

//    void apActionDone(const QString &actionID, bool local);
//    void beaconActionDone(const QString &actionID, bool local);
    bool removeDoneBeaconAction(const QString &actionId);
//    void beaconActionFailed(const QString &actionID, bool local, const QString &failMessage, const QString &actionDetails);

    QVariantMap toMap() const;

    void actionHandler();

    void resetContent();

    void commTimeout(int timeoutCount);

    void reportAPStatus();

    void queryBackend();

    void actionDeletedFromBackend(const QString &actionId);

signals:
    /// State machine related signals
    void syncWritten();
    void syncSent();
    void beaconDataReceived();
    void attRequestReceived();

    /// Emitted when a GetContent response has been received
    /// @todo Add a fancy parameter?
    void contentReceived();

private:

    DASH7CommunicationStateMachine *m_commStateMachine;
    ApplicationStateMachine        *m_appStateMachine;

    /// Maximum amount of Content packets that can be sent after the att
    quint8 m_maxPacketsPerCycle;

    ContentList m_contentList;
    OutdatedDevices m_outDatedDevicesList;
    /// Used to temporarily store new activeContent lists & new contents received from the backend, that we were unable to add to the actual content list because we were in the wrong state
    /// @todo Create a wrapper class/struct for this hideous thing
    QList<
        QPair<
            QList<quint16>,
            QMap <quint16, ContentPacket*>
        >
    > m_tempContentList;

    /// @todo Remove this and use the value from the (SC)Tag class (?)
    float m_tagVoltageBase;

    QList<Action*> m_beaconActionList;

    /// These are used to store the contents of the ISFB files 0xA1 & 0xA2
    QByteArray m_A1Data;
    QByteArray m_A2Data;

    /// @todo Should these be QVariantLists/-Maps right from the getgo? Right now we have to make a conversion everytime we send this data to the backend.
    /// @todo Then again, this way makes updating the values easier (or does it?)
    QHash<QString, QPair<qint8, uint> > m_apRSSIList;
    QHash<QString, QPair<qint8, uint> > m_beaconRSSIList;

    QHash<QString, SCTag*> m_tagList;   ///< key is the VID
};


#endif // SC1_CONTROLLERLOGIC_H
