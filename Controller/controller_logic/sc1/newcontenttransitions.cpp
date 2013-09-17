#include "sc1/newcontenttransitions.h"

NewContentSentTransition::NewContentSentTransition(ApplicationStateMachine *app, DASH7CommunicationStateMachine *comm)
    : QSignalTransition((QObject*)comm, SIGNAL(contentTransmissionDone(quint16)))
{
    m_appStateMachine  = app;
    m_commStateMachine = comm;
}

bool NewContentSentTransition::eventTest(QEvent *e)
{
    if (!QSignalTransition::eventTest(e)) return false;

    QStateMachine::SignalEvent *se = static_cast<QStateMachine::SignalEvent*>(e);
    /// Check if all the new data has been sent but not yet 2 times
    return ((se->arguments().at(0).toUInt() >= m_appStateMachine->m_contentList->latestRevision()) &&
            (m_appStateMachine->m_contentTransmissionCount < (m_appStateMachine->m_maxContentTransmissionCycles - 1) ));
}

void NewContentSentTransition::onTransition(QEvent *event)
{
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "AppStateMachine new content sent";
    Q_UNUSED(event);
    /// Increment content transmission count variable
    m_appStateMachine->m_contentTransmissionCount++;
    /// Reset comm state machine's revision to send variable
    m_commStateMachine->setRevisionToSend(m_appStateMachine->m_uploadedRevision + 1);
}


AllNewContentSentTransition::AllNewContentSentTransition(ApplicationStateMachine *app, DASH7CommunicationStateMachine *comm)
    : QSignalTransition(comm, SIGNAL(contentTransmissionDone(quint16)))
{
    m_appStateMachine  = app;
    m_commStateMachine = comm;
}

bool AllNewContentSentTransition::eventTest(QEvent *e)
{
    if (!QSignalTransition::eventTest(e)) return false;

    QStateMachine::SignalEvent *se = static_cast<QStateMachine::SignalEvent*>(e);
    /// Check if all the new data has been sent 2 times
    return ((se->arguments().at(0).toUInt() >= m_appStateMachine->m_contentList->latestRevision()) &&
            (m_appStateMachine->m_contentTransmissionCount >= (m_appStateMachine->m_maxContentTransmissionCycles - 1) ));
}

void AllNewContentSentTransition::onTransition(QEvent *event)
{
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "AppStateMachine new content sent " << m_appStateMachine->m_maxContentTransmissionCycles << " times";
    Q_UNUSED(event);
    /// Set the last uploaded revision number to the highest received revision number
    m_appStateMachine->m_uploadedRevision = m_appStateMachine->m_contentList->latestRevision();
    /// Clear the transmission count variable
    m_appStateMachine->m_contentTransmissionCount = 0;
//    /// Reset the tag listen bit in the sync message
//    m_commStateMachine->requestTagListenOff();
    /// Reset the revision to send variable to -1
    m_commStateMachine->resetRevisionToSend();
}


TagResetToNewContentTransition::TagResetToNewContentTransition(ApplicationStateMachine *app, DASH7CommunicationStateMachine *comm)
    : QSignalTransition(comm, SIGNAL(noTagsToReset()))
{
    m_appStateMachine = app;
}

bool TagResetToNewContentTransition::eventTest(QEvent *e)
{
    if (!QSignalTransition::eventTest(e)) return false;

    /// Check if there is new content to send
    return m_appStateMachine->m_uploadedRevision < m_appStateMachine->m_contentList->latestRevision();
}


TagResetToNormalStateTransition::TagResetToNormalStateTransition(ApplicationStateMachine *app, DASH7CommunicationStateMachine *comm)
    : QSignalTransition(comm, SIGNAL(noTagsToReset()))
{
    m_appStateMachine = app;
}

bool TagResetToNormalStateTransition::eventTest(QEvent *e)
{
    if (!QSignalTransition::eventTest(e)) return false;

    /// Check if there is no new content to send
    return m_appStateMachine->m_uploadedRevision >= m_appStateMachine->m_contentList->latestRevision();
}
