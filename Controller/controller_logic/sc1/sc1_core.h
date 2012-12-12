#ifndef SC1_CONTROLLERLOGIC_H
#define SC1_CONTROLLERLOGIC_H

#include <QObject>
#include "controllercore.h"
#include "actions/contentactions.h"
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
    explicit SC1_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, QString apID, QObject *parent = 0);

    explicit SC1_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, const QVariantMap &data, QObject *parent = 0);
    
public slots:
    bool writeSync(bool tagListen, bool beaconListen, quint16 revision);
    bool writeATT(quint16 revnum, quint8 packetCount, quint8 command, const QList<QPair<QString, quint16> > *data = 0);
    bool writeContentToSend(const QList<ContentPacket> &data);

    quint8 maxPacketCount() const { return m_maxPacketsPerCycle; }

protected slots:
    /// Handles messages sent from Client (mostly AoF & TX Done messages)
    void messageHandler(const MPipeMessage &receivedMsg);


    virtual void newActions(const QVariant &actionsJSON);
//    void newAction(const QVariant &actionJSON);

    /// AP Action handler
//    virtual void actionHandler();

    virtual bool newContent(const QVariant &content);

    virtual void newTags(const QVariant&){}

//    virtual void apActionDone(const QString &actionID, bool local);

    virtual void setParameters(const QVariantMap &parameters);

    void backendResponseHandler(int serverID, bool ok, quint32 requestID, QVariant responseData);

//protected slots:

    /// Used to save program data to disk
    void saveControllerData() const;
    QVariantMap toMap() const;
//    void newContentSyncSent();
//    void forceScreenSyncSent(){}

    void resetContent();

signals:
    void syncWritten();
    void syncSent();
    void beaconDataReceived();
    void attRequestReceived();
//    void syncWritten();     /// Do we need a signal for this, can't we just change the state in the writeSync method?
//    void newContentSent();  /// ?

private:

//    enum ContentStates
//    {
////        /// @todo These two states could be combined into a single "NormalOperation" state
////        UpToDate,
////        NotUpToDate,
//        NormalOperation,

//        WriteNewContentSync,
//        WaitingForNCSyncConfirmation,
//        SendNewContent,

//        /// These are unused at the moment and are subject to change
//        WriteShowScreenSync,
//        WaitingForSCSyncConfirmation,
//        DeliverForcedScreenContent,
//        ScreenForced,
//        BroadcastingScreenOfSync
//    };

//    enum CommunicationStates
//    {
//        Idle,
//        WaitForBeacons,
//        ReceiveTagLocations,
//        UploadContents
//    };

    DASH7CommunicationStateMachine *m_commStateMachine;
    ApplicationStateMachine        *m_appStateMachine;

//    int m_att;  /// @todo Do we need this separate int or can we just use the interval property of the m_attTimer?

    /// Maximum amount of Content packets that can be sent after the att
    quint8 m_maxPacketsPerCycle;

//    /// A map containing the current Tag content data as "targetless" ContentUploadActions
//    QMap<Client::ContentDataType, QMap<quint8, QList<ContentUploadAction*> > m_contentData;
//    /// Key is serial number, value is a "targetless" ContentUploadAction
//    QMap<quint16, ContentUploadAction*> m_contentData;
    ContentList m_contentList;
    OutdatedDevices m_outDatedDevicesList;
    /// Used to temporarily store new activeContent lists & new contents received from the backend, that we were unable to add to the actual content list because we were in the wrong state
    /// @todo Create a wrapper class/struct for this hideous thing
    QList<QPair<QList<quint16>, QMap<quint16, ContentPacket*> > > m_tempContentList;
//    ContentStates m_appState;
//    CommunicationStates m_commState;
//    quint8          m_cycleUnsentPacketCount;     /// Used to store the amount of packets not yet sent in a currently ongoing communication cycle

//    QList<ContentPacket> m_tempContentPackets;
//    QPair<QString, quint32> m_lowestTagRevNum;  /// Data pair that has the VID of the Tag with the lowest highest(lol) revision number and that revision number
//                                                /// We use quint32 instead of quint16 for rev num here because this way we can make sure that the default value (0xFFFFFFFF) is always higher than any possible serial number that the Tags may have

//    /// This is set when new content is received
//    bool           m_newContentReceived;
//    /// This is set when Gateway has up-to-date serial number information (i.e. the sync message has been updated)
//    bool           m_gatewaySyncMessageUptodate;
//    /// This is set when the up-to-date sync message has been sent
//    bool           m_sentSyncUptodate;
//    /// When this equals the ContentList::latestSerialNumber() the above boolean is set to false and the normal functionality is restored (i.e. we send the content that the tags request)
//    quint16        m_latestSentNewRevNum;

    float m_tagVoltageBase;
};


#endif // SC1_CONTROLLERLOGIC_H
