#ifndef DASH7COMMUNICATIONSTATEMACHINE_H
#define DASH7COMMUNICATIONSTATEMACHINE_H

#include <QObject>
#include <QStateMachine>
#include "sc1/applicationstatemachine.h"
#include "sc1/contentlist.h"
#include "sc1/sc1_core.h"
#include "sc1/outdateddevices.h"

class ApplicationStateMachine;
class SC1_Core;

class DASH7CommunicationStateMachine : public QObject
{
    Q_OBJECT
    friend class SC1_Core;

public:
    explicit DASH7CommunicationStateMachine(SC1_Core *core);
    void setup(ApplicationStateMachine *appStateMachine, OutdatedDevices *outdatedDevices, ContentList *contentList);

    bool beaconListenBitState() const { return m_beaconListenBitState; }
    bool tagListenBitState() const    { return m_tagListenBitState; }

signals:
    void contentTransmissionDone(quint16 highestSentRevision);
    void commCycleDone();
    void beaconActionDone(const QString &actionID);

public slots:
    void requestTagListenOn()
    {
        if(!m_tagListenBitState) m_tagListenOnRequested = true;
    }
    void requestTagListenOff()
    {
        if(m_tagListenBitState) m_tagListenOffRequested = true;
    }
    void requestBeaconListenOn()
    {
        if(!m_beaconListenBitState) m_beaconListenOnRequested = true;
    }
    void requestBeaconListenOff()
    {
        if(m_beaconListenBitState) m_beaconListenOffRequested = true;
    }


    void setRevisionToSend(quint16 revnum) { m_requestedRevision = revnum; }

    void start() { m_commStateMachine->start(); }

    void reset();

//    void addBeaconAction(Action *bAction);
//    void removeDoneBeaconAction(const QString &actionID);

private slots:
    void enteredIdleState();
    void exitedIdleState();

    void enteredWaitingForBeaconsState();
    void exitedWaitingForBeaconsState();

    void enteredAofState();
    void exitedAofState();

private:
    ContentList *m_contentList;
    OutdatedDevices * m_outdatedDevices;
    ApplicationStateMachine *m_appStateMachine;

    QStateMachine *m_commStateMachine;
    QState *m_idleState;
    QState *m_waitingForBeaconsState;
    QState *m_aofReceiveState;

    int m_requestedRevision;
    int m_revisionToSend;

    /// @todo Read these from the Gateway on start
    bool m_tagListenBitState;       /// The state of the tag listen bit in the Sync ISF
    bool m_beaconListenBitState;    /// The state of the beacon listen bit in the Sync ISF
    quint16 m_syncRevisionNumber;   /// The revision number that is written in the Sync ISF, (unnecessary?)

    bool m_tagListenOnRequested;
    bool m_tagListenOffRequested;
    bool m_beaconListenOnRequested;
    bool m_beaconListenOffRequested;

//    /// @note The Beacon Actions don't have any callbacks to inform if they have succeeded or not, so atm. we just delete them right after we have run them. "Fire & forget!"
//    /// @note Should this be moved to the SC1_Core?
//    QList<Action*> m_beaconActionList;
};

#endif // DASH7COMMUNICATIONSTATEMACHINE_H
