#ifndef NEWCONTENTTRANSITIONS_H
#define NEWCONTENTTRANSITIONS_H

#include <QSignalTransition>
#include "sc1/applicationstatemachine.h"
#include "sc1/dash7communicationstatemachine.h"

class ApplicationStateMachine;
class DASH7CommunicationStateMachine;

class NewContentSentTransition : public QSignalTransition
{
public:
    NewContentSentTransition(ApplicationStateMachine *app, DASH7CommunicationStateMachine *comm);
//        : QSignalTransition((QObject*)comm, SIGNAL(contentTransmissionDone(quint16)))
//    {
//        m_appStateMachine  = app;
//        m_commStateMachine = comm;
//    }
protected:
    bool eventTest(QEvent *e);
//    {
//        if (!QSignalTransition::eventTest(e))
//            return false;
//        QStateMachine::SignalEvent *se = static_cast<QStateMachine::SignalEvent*>(e);
//        /// Check if all the new data has been sent but not yet 3 times
//        return ((se->arguments().at(0).toUInt() == m_appStateMachine->m_contentList->highestRevision()) &&
//                (m_appStateMachine->m_contentTransmissionCount < 2));
//    }

    void onTransition(QEvent *event);
//    {
//        Q_UNUSED(event);
//        /// Increment content transmission count variable
//        m_appStateMachine->m_contentTransmissionCount++;
//        /// Reset comm state machine's revision to send variable
//        m_commStateMachine->setRevisionToSend(m_appStateMachine->m_uploadedRevision);
//    }

    ApplicationStateMachine *m_appStateMachine;
    DASH7CommunicationStateMachine *m_commStateMachine;
};

class AllNewContentSentTransition : public QSignalTransition
{
public:
    AllNewContentSentTransition(ApplicationStateMachine *app, DASH7CommunicationStateMachine *comm);
//        : QSignalTransition(comm, SIGNAL(contentTransmissionDone(quint16)))
//    {
//        m_appStateMachine  = app;
//        m_commStateMachine = comm;
//    }
protected:
    bool eventTest(QEvent *e);
//    {
//        if (!QSignalTransition::eventTest(e))
//            return false;
//        QStateMachine::SignalEvent *se = static_cast<QStateMachine::SignalEvent*>(e);
//        /// Check if all the new data has been sent 3 times
//        return ((se->arguments().at(0).toUInt() == m_appStateMachine->m_contentList->highestRevision()) &&
//                (m_appStateMachine->m_contentTransmissionCount == 2));
//    }

    void onTransition(QEvent *event);
//    {
//        Q_UNUSED(event);
//        /// Set the last uploaded revision number to the highest received revision number
//        m_appStateMachine->m_uploadedRevision = m_appStateMachine->m_contentList->highestRevision();
//        /// Reset the tag listen bit in the sync message
//        m_commStateMachine->requestTagListenOff();
//    }

    ApplicationStateMachine *m_appStateMachine;
    DASH7CommunicationStateMachine *m_commStateMachine;
};

#endif // NEWCONTENTTRANSITIONS_H
