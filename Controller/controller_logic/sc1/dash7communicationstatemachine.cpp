#include "dash7communicationstatemachine.h"

DASH7CommunicationStateMachine::DASH7CommunicationStateMachine(ApplicationStateMachine *appStateMachine, ContentList *contentList, SC1_Core *core) :
    QObject(parent)
{
    m_contentList       = contentList;
    m_appStateMachine   = appStateMachine;

    m_commStateMachine  = new QStateMachine(this);
    m_idle              = new QState(m_commStateMachine);
    m_waitingForBeacons = new QState(m_commStateMachine);
    m_aofReceive        = new QState(m_commStateMachine);
//    m_uploadContent     = new QState(m_commStateMachine);

//    QObject::connect(m_idle, SIGNAL(entered()), this, SIGNAL(commCycleDone()));
//    QObject::connect(m_idle, SIGNAL(entered()), core, SLOT(writeSync()));   /// @todo This might need to be changed, we might need to send a parameter with the signal
    QObject::connect(m_idle, SIGNAL(entered()), this, SLOT(enteredIdleState()));
    QObject::connect(m_idle, SIGNAL(exited()), this, SLOT(exitedIdleState()));
    m_idle->addTransition(core, SIGNAL(syncSent()), m_waitingForBeacons);

    m_waitingForBeacons->addTransition(core, SIGNAL(beaconDataReceived()), m_aofReceive);

    m_aofReceive->addTransition(core, SIGNAL(attRequestReceived()), m_idle);

    /// @todo Might need to start this in a separate method and run that after ALL the other classes hanve been instantiated as well to avoid segfaults.
    m_commStateMachine->start();
}

void DASH7CommunicationStateMachine::enteredIdleState()
{
    emit commCycleDone();
    /// @todo Find out if we can/should have both the tag & beacon listen bits on
    /// Check if we need to write sync
    /// @note There is probably a cleaner/better way to do this instead of this horrible if/else-monster, but i'm too dumb to figure it out
    if(m_tagListenOnRequested && m_beaconListenOnRequested)
    {
        if(((SC1_Core*)parent())->writeSync(true, true, m_contentList->highestRevision()))
        {
            m_syncRevisionNumber        = m_contentList->highestRevision();
            m_tagListenBitState         = true;
            m_beaconListenBitState      = true;
            m_tagListenOnRequested      = false;
            m_beaconListenOnRequested   = false;
        }
    }
    else if(m_tagListenOnRequested && m_beaconListenOffRequested)
    {
        if(((SC1_Core*)parent())->writeSync(true, false, m_contentList->highestRevision()))
        {
            m_syncRevisionNumber        = m_contentList->highestRevision();
            m_tagListenBitState         = true;
            m_beaconListenBitState      = false;
            m_tagListenOnRequested      = false;
            m_beaconListenOffRequested  = false;
        }
    }
    else if(m_tagListenOffRequested && m_beaconListenOnRequested)
    {
        if(((SC1_Core*)parent())->writeSync(false, true, m_contentList->highestRevision()))
        {
            m_syncRevisionNumber        = m_contentList->highestRevision();
            m_tagListenBitState         = false;
            m_beaconListenBitState      = true;
            m_tagListenOffRequested     = false;
            m_beaconListenOnRequested   = false;
        }
    }
    else if(m_tagListenOffRequested && m_beaconListenOffRequested)
    {
        if(((SC1_Core*)parent())->writeSync(false, false, m_contentList->highestRevision()))
        {
            m_syncRevisionNumber        = m_contentList->highestRevision();
            m_tagListenBitState         = false;
            m_beaconListenBitState      = false;
            m_tagListenOffRequested     = false;
            m_beaconListenOffRequested  = false;
        }
    }
    else if(m_tagListenOnRequested)
    {
        if(((SC1_Core*)parent())->writeSync(true, m_beaconListenBitState, m_contentList->highestRevision()))
        {
            m_syncRevisionNumber        = m_contentList->highestRevision();
            m_tagListenBitState         = true;
            m_tagListenOnRequested      = false;
        }
    }
    else if(m_tagListenOffRequested)
    {
        if(((SC1_Core*)parent())->writeSync(false, m_beaconListenBitState, m_contentList->highestRevision()))
        {
            m_syncRevisionNumber        = m_contentList->highestRevision();
            m_tagListenBitState         = false;
            m_tagListenOffRequested     = false;
        }
    }
    else if(m_beaconListenOnRequested)
    {
        if(((SC1_Core*)parent())->writeSync(m_tagListenBitState, true, m_contentList->highestRevision()))
        {
            m_syncRevisionNumber        = m_contentList->highestRevision();
            m_beaconListenBitState      = true;
            m_beaconListenOnRequested   = false;
        }
    }
    else if(m_beaconListenOffRequested)
    {
        if(((SC1_Core*)parent())->writeSync(m_tagListenBitState, false, m_contentList->highestRevision()))
        {
            m_syncRevisionNumber        = m_contentList->highestRevision();
            m_beaconListenBitState      = false;
            m_beaconListenOffRequested  = false;
        }
    }
}

void DASH7CommunicationStateMachine::exitedIdleState()
{
    if(m_requestedRevision > -1)
    {
        m_revisionToSend = m_requestedRevision;
        m_requestedRevision = -1;
    }
}

void DASH7CommunicationStateMachine::exitedAofState()
{
    /// Write ATT, check if we need to send data
    if(m_revisionToSend >= m_contentList->highestRevision())
    {
        /// No data to send
    }
}


