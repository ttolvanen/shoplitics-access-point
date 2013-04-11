#include "dash7communicationstatemachine.h"

DASH7CommunicationStateMachine::DASH7CommunicationStateMachine(SC1_Core *core) : QObject(core)
{
    m_cycleCounter = 0;
    m_statusReportFrequency = 600;  /// Half an hour(?)
}

void DASH7CommunicationStateMachine::setup(ApplicationStateMachine *appStateMachine, OutdatedDevices *outdatedDevices, ContentList *contentList)
{
    m_contentList       = contentList;
    m_appStateMachine   = appStateMachine;
    m_outdatedDevices   = outdatedDevices;

    m_watchdog = new QTimer(this);
    QObject::connect(m_watchdog, SIGNAL(timeout()), this, SLOT(watchdogTimeout()));
    m_timeoutCount = 0;
    m_watchdog->start(20000);

    m_commStateMachine       = new QStateMachine(this);
    m_idleState              = new QState(m_commStateMachine);
    m_idleState->setObjectName("IdleState");
    m_waitingForBeaconsState = new QState(m_commStateMachine);
    m_waitingForBeaconsState->setObjectName("WaitingForBeaconsState");
    m_aofReceiveState        = new QState(m_commStateMachine);
    m_aofReceiveState->setObjectName("AOFReceiveState");

    m_requestedRevision      = -1;
    m_revisionToSend         = -1;

    m_tagListenBitState      = false;
    m_beaconListenBitState   = false;

    m_tagListenOnRequested     = false;
    m_tagListenOffRequested    = false;
    m_beaconListenOnRequested  = false;
    m_beaconListenOffRequested = false;

    QObject::connect(m_idleState, SIGNAL(entered()), this, SLOT(enteredIdleState()));
    QObject::connect(m_idleState, SIGNAL(exited()), this, SLOT(exitedIdleState()));
    m_idleState->addTransition(parent(), SIGNAL(syncSent()), m_waitingForBeaconsState);
//    m_idleState->addTransition(parent(), SIGNAL(syncSent()), m_aofReceiveState);    /// @test m_waitingForBeaconsState is disabled atm. Uncomment above line and comment this when enabling.

    QObject::connect(m_waitingForBeaconsState, SIGNAL(entered()), this, SLOT(enteredWaitingForBeaconsState()));
    QObject::connect(m_waitingForBeaconsState, SIGNAL(exited()), this, SLOT(exitedWaitingForBeaconsState()));
    m_waitingForBeaconsState->addTransition(parent(), SIGNAL(beaconDataReceived()), m_aofReceiveState);
//    m_waitingForBeaconsState->addTransition(parent(), SIGNAL(syncSent()), m_aofReceiveState);   /// Just in case

    QObject::connect(m_aofReceiveState, SIGNAL(entered()), this, SLOT(enteredAofState()));
    QObject::connect(m_aofReceiveState, SIGNAL(exited()), this, SLOT(exitedAofState()));
    m_aofReceiveState->addTransition(parent(), SIGNAL(attRequestReceived()), m_idleState);

    m_commStateMachine->setInitialState(m_idleState);
}


void DASH7CommunicationStateMachine::enteredIdleState()
{
    /// Commented out because the state machine will always enter this state when it has started so the watchdog timer will always start, the reset is done instead in the "exited-" method
//    /// Reset watchdog
//    m_timeoutCount = 0;
//    m_watchdog->start(10000);

//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "D7CommStateMachine entered idle state";

    /// increment cycle counter and emit status report signal if necessary
    if(++m_cycleCounter >= m_statusReportFrequency)
    {
        m_cycleCounter = 0;
        emit reportStatus();
    }

    emit commCycleDone();

    /// Check the listen bit states
    bool tagListenToWrite, beaconListenToWrite;
    if(m_tagListenOnRequested)          tagListenToWrite    = true;
    else if(m_tagListenOffRequested)    tagListenToWrite    = false;
    else                                tagListenToWrite    = m_tagListenBitState;

    if(m_beaconListenOnRequested)       beaconListenToWrite = true;
    else if(m_beaconListenOffRequested) beaconListenToWrite = false;
    else                                beaconListenToWrite = m_beaconListenBitState;

    /// Try to write the sync data
    if(((SC1_Core*)parent())->writeSync(tagListenToWrite, beaconListenToWrite, m_contentList->latestRevision()))
    {
        m_syncRevisionNumber        = m_contentList->latestRevision();
        m_tagListenBitState         = tagListenToWrite;
        m_beaconListenBitState      = beaconListenToWrite;

        if(m_tagListenOnRequested)       m_tagListenOnRequested  = false;
        else if(m_tagListenOffRequested) m_tagListenOffRequested = false;

        if(m_beaconListenOnRequested)       m_beaconListenOnRequested  = false;
        else if(m_beaconListenOffRequested) m_beaconListenOffRequested = false;
    }

//    /// @todo Find out if we can/should have both the tag & beacon listen bits on
//    /// Check if we need to write sync
//    /// @note There is probably a cleaner/better way to do this instead of this horrible if/else-monster, but i'm too dumb to figure it out
//    if(m_tagListenOnRequested && m_beaconListenOnRequested)
//    {
//        if(((SC1_Core*)parent())->writeSync(true, true, m_contentList->latestRevision()))
//        {
//            m_syncRevisionNumber        = m_contentList->latestRevision();
//            m_tagListenBitState         = true;
//            m_beaconListenBitState      = true;
//            m_tagListenOnRequested      = false;
//            m_beaconListenOnRequested   = false;
//        }
//    }
//    else if(m_tagListenOnRequested && m_beaconListenOffRequested)
//    {
//        if(((SC1_Core*)parent())->writeSync(true, false, m_contentList->latestRevision()))
//        {
//            m_syncRevisionNumber        = m_contentList->latestRevision();
//            m_tagListenBitState         = true;
//            m_beaconListenBitState      = false;
//            m_tagListenOnRequested      = false;
//            m_beaconListenOffRequested  = false;
//        }
//    }
//    else if(m_tagListenOffRequested && m_beaconListenOnRequested)
//    {
//        if(((SC1_Core*)parent())->writeSync(false, true, m_contentList->latestRevision()))
//        {
//            m_syncRevisionNumber        = m_contentList->latestRevision();
//            m_tagListenBitState         = false;
//            m_beaconListenBitState      = true;
//            m_tagListenOffRequested     = false;
//            m_beaconListenOnRequested   = false;
//        }
//    }
//    else if(m_tagListenOffRequested && m_beaconListenOffRequested)
//    {
//        if(((SC1_Core*)parent())->writeSync(false, false, m_contentList->latestRevision()))
//        {
//            m_syncRevisionNumber        = m_contentList->latestRevision();
//            m_tagListenBitState         = false;
//            m_beaconListenBitState      = false;
//            m_tagListenOffRequested     = false;
//            m_beaconListenOffRequested  = false;
//        }
//    }
//    else if(m_tagListenOnRequested)
//    {
//        if(((SC1_Core*)parent())->writeSync(true, m_beaconListenBitState, m_contentList->latestRevision()))
//        {
//            m_syncRevisionNumber        = m_contentList->latestRevision();
//            m_tagListenBitState         = true;
//            m_tagListenOnRequested      = false;
//        }
//    }
//    else if(m_tagListenOffRequested)
//    {
//        if(((SC1_Core*)parent())->writeSync(false, m_beaconListenBitState, m_contentList->latestRevision()))
//        {
//            m_syncRevisionNumber        = m_contentList->latestRevision();
//            m_tagListenBitState         = false;
//            m_tagListenOffRequested     = false;
//        }
//    }
//    else if(m_beaconListenOnRequested)
//    {
//        if(((SC1_Core*)parent())->writeSync(m_tagListenBitState, true, m_contentList->latestRevision()))
//        {
//            m_syncRevisionNumber        = m_contentList->latestRevision();
//            m_beaconListenBitState      = true;
//            m_beaconListenOnRequested   = false;
//        }
//    }
//    else if(m_beaconListenOffRequested)
//    {
//        if(((SC1_Core*)parent())->writeSync(m_tagListenBitState, false, m_contentList->latestRevision()))
//        {
//            m_syncRevisionNumber        = m_contentList->latestRevision();
//            m_beaconListenBitState      = false;
//            m_beaconListenOffRequested  = false;
//        }
//    }
//    else
//    {
//        if(((SC1_Core*)parent())->writeSync(m_tagListenBitState, m_beaconListenBitState, m_contentList->latestRevision()))
//        {
//            m_syncRevisionNumber        = m_contentList->latestRevision();
//        }
//    }
}

void DASH7CommunicationStateMachine::exitedIdleState()
{
    /// Reset watchdog
    m_timeoutCount = 0;
    m_watchdog->start(20000);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "D7CommStateMachine exited idle state";

    m_outdatedDevices->clear();
    /// Check if there are any undone ResetTagActions and emit the corresponding signal
    if(this->hasUndoneResetTagActions()) emit tagsToReset();
    else                                 emit noTagsToReset();
    /// If a revision is requested for sending set the m_revisionToSend variable
    /// @todo should we check that if the AppStateMachine state is sendNewContentState as well?
    if(m_requestedRevision > -1)
    {
        m_revisionToSend = m_requestedRevision;
        m_requestedRevision = -1;
    }
}

void DASH7CommunicationStateMachine::enteredWaitingForBeaconsState()
{
    /// Reset watchdog
    m_timeoutCount = 0;
    m_watchdog->start(20000);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "D7CommStateMachine entered waiting for beacons state";
}

void DASH7CommunicationStateMachine::exitedWaitingForBeaconsState()
{
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "D7CommStateMachine exited waiting for beacons state";
}

void DASH7CommunicationStateMachine::enteredAofState()
{
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "D7CommStateMachine entered AOF state";
}

void DASH7CommunicationStateMachine::exitedAofState()
{
    QSet<QAbstractState*> currentAppState  = m_appStateMachine->m_appStateMachine->configuration();
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "Current AppStateMachine state: " << (*currentAppState.begin())->objectName();

    /// Reset watchdog
    m_timeoutCount = 0;
    m_watchdog->start(20000);

    /// If the appStateMachine is in TagResetState, we send the reset command
    if(currentAppState.contains(m_appStateMachine->m_resetTagState))
    {
        /// Create the ATT data list
        /// @note ATT data can only have a maximum of 10 data "rows"
        QList<QString> attData;     ///< Tag Vids
        QList<QString> actionIds;   ///< used to temporarily store the Ids of the Actions that are run
        QMap<QString, ResetTagAction *>::ConstIterator i = m_resetTagActions.constBegin();
        int j = 0;
        while(i != m_resetTagActions.constEnd() && j < 10)
        {
            /// Only "run" Actions that have been tried under 3 times
            if(i.value()->resetCount < 3)
            {
                /// Also, if there are several reset actions for one tag, run only one
                if(!attData.contains(i.value()->tagVid))
                {
                    attData.append(i.value()->tagVid);
                    actionIds.append(i.value()->actionId);  ///< Store the ActionId for later use
                }
            }
            i++;
            j++;
        }

        /// Just in case
        if(Q_UNLIKELY(attData.isEmpty())) return;

        /// (Try to) write the ATT
        if(qobject_cast<SC1_Core *>(parent())->writeATT(0, 0, SC1_Core::ResetTagCommand, attData))
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "Wrote ATT, reset tag command for " << attData.count() << "tags";

            /// If we managed to write the ATT we must increment the resetCounter in the Actions and if an Action has been "run" enough times, delete it
            foreach(QString actionId, actionIds)
            {
                if(++m_resetTagActions.value(actionId)->resetCount >= 3)
                {
                    /// Action done, emit signal
                    emit actionDone(actionId, false);
                }
            }
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "Failed to write ATT, reset tag command for " << attData.count() << "tags";
        }
    }
    /// Write ATT, check if we need to send data
    else if(m_revisionToSend >= 0 && m_revisionToSend <= m_contentList->latestRevision())
    {
        QList<ContentPacket> dataToSend;
        bool skip = false;
//        if(m_revisionToSend > 0)
//        {
            dataToSend = m_contentList->getPackets(m_revisionToSend, qobject_cast<SC1_Core *>(parent())->maxPacketCount(), &skip);
//        }
//        else
//        {
//            /// Is this necessary? No ContentPacket should never have the revision number 0.
//            dataToSend = m_contentList->getPackets(m_revisionToSend, ((SC1_Core*)parent())->maxPacketCount(), &skip);
//        }

        /// Check if there were any content packets with the given requirements (should always be at this point?)
        if(Q_UNLIKELY(dataToSend.isEmpty()))
        {
            /// No data to send
            if(qobject_cast<SC1_Core *>(parent())->writeATT(0, 0, SC1_Core::NoCommand))
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "Wrote ATT, no data to send even though m_revisionToSend < highestRevision";
            }
            else
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "Failed to write ATT, no data to send even though m_revisionToSend < highestRevision";
            }
            return;
        }

        /// Check if we need to skip revision number(s)
        if(skip)
        {
            /// Check to which revision number we need to skip
//            quint16 skipto = m_contentList->nextPacketRevision(m_revisionToSend);
            quint16 skipto = dataToSend.first().packetRevisionNumber();
            /// We have to send a revision number that is actually one lower than the revision we are skipping to.
            skipto--;
            /// Get VIDs of all tags that have a lower revision number
            QList<QString> tags = m_outdatedDevices->getVIDsOfTagsWithLowerRevision(skipto);

            /// Create the ATT data list
            /// @note ATT data can only have a maximum of 10 data "rows"
            QList<QPair<QString, quint16> > attData;
            for(int i = 0; i < tags.count() && i < 10; i++)
            {
                attData.append(QPair<QString,quint16>(tags.at(i),skipto));
            }

            /// Check if the attData is empty
            if(!attData.isEmpty())
            {
                if(qobject_cast<SC1_Core *>(parent())->writeATT(dataToSend.first().packetRevisionNumber(), dataToSend.count(), SC1_Core::SkipRevisionCommand, attData))
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "Wrote ATT, revnum:" << dataToSend.first().packetRevisionNumber()
                             << "packet count:" << dataToSend.count() << "Skip on";
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "Failed to write ATT, revnum:" << dataToSend.first().packetRevisionNumber()
                             << "packet count:" << dataToSend.count() << "Skip on";
                }
            }
            else
            {
//                /// @test We write skip to all tags here for testing purposes. NEVER DO THIS IN PRODUCTION VERSION!!!!
//                attData.append(QPair<QString,quint16> ("FFFF",skipto));
                if(qobject_cast<SC1_Core *>(parent())->writeATT(dataToSend.first().packetRevisionNumber(), dataToSend.count(), SC1_Core::NoCommand))
//                if(((SC1_Core*)parent())->writeATT(dataToSend.first().packetRevisionNumber(), dataToSend.count(), 0x04, &attData))
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "Wrote ATT, revnum:" << dataToSend.first().packetRevisionNumber()
                             << "packet count:" << dataToSend.count() << "Skip on";
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "Failed to write ATT, revnum:" << dataToSend.first().packetRevisionNumber()
                             << "packet count:" << dataToSend.count() << "Skip on";
                }
            }
        }
        else
        {
            if(qobject_cast<SC1_Core *>(parent())->writeATT(dataToSend.first().packetRevisionNumber(), dataToSend.count(), SC1_Core::NoCommand))
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "Wrote ATT, revnum:" << dataToSend.first().packetRevisionNumber()
                         << "packet count:" << dataToSend.count() << "Skip off";
            }
            else
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "Failed to write ATT, revnum:" << dataToSend.first().packetRevisionNumber()
                         << "packet count:" << dataToSend.count() << "Skip off";
            }
        }

        /// Write the actual data packets in the Gateway's SRAM for sending
        qobject_cast<SC1_Core *>(parent())->writeContentToSend(dataToSend);
        /// Set the m_revisionToSend accoring to the app state machine state
        if(currentAppState.contains(m_appStateMachine->m_sendNewContentState))
        {
            /// update revision to send
            m_revisionToSend = dataToSend.last().packetRevisionNumber() + 1;
            /// @todo The m_revisionToSend should probably be set to -1 here, and it should be reset by the AppStateMachine through the m_requestedRevision?
        }
        else
        {
            /// Reset the "revision to send" variable
            m_revisionToSend = -1;
//            /// Reset the "revision to send" variable to the highest revision number (is this ok?)
//            m_revisionToSend = m_contentList->highestRevision();
        }
        /// Emit signal with the revision number of the last packet we just sent
        emit contentTransmissionDone(dataToSend.last().packetRevisionNumber());
    }
    else
    {
        /// No data to send
        if(qobject_cast<SC1_Core *>(parent())->writeATT(0, 0, SC1_Core::NoCommand))
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "Wrote ATT, no data to send";
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "Failed to write ATT, no data to send";
        }

        /// Error handling
        /// If we somehow got in the sendNewContentState with no new content then we will never get out because we will never enter the above if-branch
//        QSet<QAbstractState*> currentAppState  = m_appStateMachine->m_appStateMachine->configuration();
        if(currentAppState.contains(m_appStateMachine->m_sendNewContentState))
        {
            emit contentTransmissionDone(m_revisionToSend);
        }
    }
}

void DASH7CommunicationStateMachine::watchdogTimeout()
{
    m_timeoutCount++;
    if(m_timeoutCount > 1)
    {
        /// Stop the timer for the duration of the reprogramming and reset the count variable
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "D7CommStateMachine watchdog stopped for the duration of the reprogramming";
        m_watchdog->stop();
        emit commTimeout(m_timeoutCount);
        m_timeoutCount = 0;
    }
    else
    {
        emit commTimeout(m_timeoutCount);
    }
}


void DASH7CommunicationStateMachine::reset()
{
    m_requestedRevision = -1;
    m_revisionToSend = -1;

    m_tagListenOnRequested     = false;
    m_tagListenOffRequested    = true;
    m_beaconListenOnRequested  = false;
    m_beaconListenOffRequested = true;

    QList<QString> actionIds = m_resetTagActions.keys();
    foreach(QString actionId, actionIds)
    {
        delete m_resetTagActions.take(actionId);
    }
}


void DASH7CommunicationStateMachine::resetTag(const QString &tagId, const QString &actionId)
{
    /// Check if we already have this Action
    if(m_resetTagActions.keys().contains(actionId)) return;
    ResetTagAction *resetTag = new ResetTagAction;
    resetTag->tagVid = tagId;
    /// Parse the id to VID if necessary
    if(resetTag->tagVid.length() > 4) resetTag->tagVid = resetTag->tagVid.left(2) + resetTag->tagVid.right(2);
    else while(resetTag->tagVid.length() < 4) resetTag->tagVid.prepend('0');
    resetTag->actionId = actionId;
    resetTag->resetCount = 0;
    m_resetTagActions.insert(actionId, resetTag);
}

bool DASH7CommunicationStateMachine::hasUndoneResetTagActions() const
{
    QMap<QString, ResetTagAction *>::ConstIterator i = m_resetTagActions.constBegin();
    while(i != m_resetTagActions.constEnd())
    {
        if(i.value()->resetCount < 3) return true;
        i++;
    }
    return false;
}

bool DASH7CommunicationStateMachine::hasResetTagActions() const
{
    return !m_resetTagActions.isEmpty();
}


bool DASH7CommunicationStateMachine::deleteAction(const QString &actionId)
{
    if(m_resetTagActions.contains(actionId))
    {
        delete m_resetTagActions.take(actionId);
        return true;
    }
    return false;   ///< Action not found
}
