#include "applicationstatemachine.h"

ApplicationStateMachine::ApplicationStateMachine(ContentList *contentList, DASH7CommunicationStateMachine *commStateMachine,
                                                 QList<QPair<QList<quint16>, QMap<quint16, ContentPacket *> > > *tempContentList, SC1_Core *core) :
    QObject(core)
{
    m_appStateMachine       = new QStateMachine(this);
    m_normalOperationState  = new QState(m_appStateMachine);
    m_writeSyncState        = new QState(m_appStateMachine);
    m_waitSyncState         = new QState(m_appStateMachine);
    m_sendNewContentState   = new QState(m_appStateMachine);

    m_newContentSentTransition    = new NewContentSentTransition(this, commStateMachine);
    m_allNewContentSentTransition = new AllNewContentSentTransition(this, commStateMachine);

    m_contentList = contentList;
    m_commStateMachine = commStateMachine;
    m_tempContentList = tempContentList;

    m_uploadedRevision = 0;
    m_contentTransmissionCount = 0;

    QObject::connect(m_normalOperationState, SIGNAL(entered()), this, SLOT(enteredNormalOperationState()));
    m_normalOperationState->addTransition(m_contentList, SIGNAL(newContentAdded()), m_writeSyncState);

    QObject::connect(m_writeSyncState, SIGNAL(entered()), this, SLOT(enteredWriteSyncState()));
    m_writeSyncState->addTransition(core, SIGNAL(syncWritten()), m_waitSyncState);

    QObject::connect(m_waitSyncState, SIGNAL(exited()), this, SLOT(exitedWaitSyncState()));
    m_waitSyncState->addTransition(core, SIGNAL(syncSent()), m_sendNewContentState);

    m_allNewContentSentTransition->setTargetState(m_normalOperationState);
    m_sendNewContentState->addTransition(m_newContentSentTransition);
    m_sendNewContentState->addTransition(m_allNewContentSentTransition);

    m_appStateMachine->setInitialState(m_normalOperationState);
}

void ApplicationStateMachine::enteredNormalOperationState()
{
    /// Check if there are any content in the m_tempContentList, and if there is put it in the m_contentList and go to waitSyncState
    if(!m_tempContentList->isEmpty())
    {
        QPair<QList<quint16>,
              QMap<quint16, ContentPacket*> > revisionListContentPair = m_tempContentList->takeFirst();
        m_contentList->deleteObsoleteContent(revisionListContentPair.first);
        m_contentList->addContent(revisionListContentPair.second);  /// m_contentList will emit the signal that causes the state change
    }
}

void ApplicationStateMachine::enteredWriteSyncState()
{
    m_commStateMachine->setRevisionToSend(m_uploadedRevision);
    m_commStateMachine->requestTagListenOn();
}


void ApplicationStateMachine::exitedWaitSyncState()
{
    m_contentTransmissionCount = 0;
}
