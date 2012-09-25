#ifndef DASH7COMMUNICATIONSTATEMACHINE_H
#define DASH7COMMUNICATIONSTATEMACHINE_H

#include <QObject>
#include <QStateMachine>
#include "applicationstatemachine.h"
#include "contentlist.h"
#include "sc1_core.h"

class DASH7CommunicationStateMachine : public QObject
{
    Q_OBJECT
    friend class SC1_Core;

public:
    explicit DASH7CommunicationStateMachine(ApplicationStateMachine *appStateMachine, ContentList *contentList, SC1_Core *core);
    
signals:
    void contentTransmissionDone(quint16 highestSentRevision);
    void commCycleDone();

public slots:
    void requestTagListenOn()   { m_tagListenOnRequested     = true; }
    void requestTagListenOff()  { m_tagListenOffRequested    = true; }
    void requestTagListenOn()   { m_beaconListenOnRequested  = true; }
    void requestTagListenOff()  { m_beaconListenOffRequested = true; }

private slots:
    void enteredIdleState();
    void exitedIdleState();

    void exitedAofState();

private:
    ContentList *m_contentList;
    ApplicationStateMachine *m_appStateMachine;

    QStateMachine *m_commStateMachine;
    QState *m_idle;
    QState *m_waitingForBeacons;
    QState *m_aofReceive;
//    QState *m_uploadContent;

    quint16 m_requestedRevision;
    quint16 m_revisionToSend;
    int sentCounter;

    /// @todo Read these from the Gateway on start
    bool m_tagListenBitState;       /// The state of the tag listen bit in the Sync ISF
    bool m_beaconListenBitState;    /// The state of the beacon listen bit in the Sync ISF
    quint16 m_syncRevisionNumber;   /// The revision number that is written in the Sync ISF, (unecessary?)

    bool m_tagListenOnRequested;
    bool m_tagListenOffRequested;
    bool m_beaconListenOnRequested;
    bool m_beaconListenOffRequested;
};

#endif // DASH7COMMUNICATIONSTATEMACHINE_H
