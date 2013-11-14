#include "applicationstatemachine.h"

ApplicationStateMachine::ApplicationStateMachine(SC1_Core *core) : QObject(core)
{
    m_start = true;
}

void ApplicationStateMachine::setup(ContentList *contentList, DASH7CommunicationStateMachine *commStateMachine, QList<QPair<QList<quint16>,
                                    QMap<quint16, ContentPacket *> > > *tempContentList)
{
    /// Contruct and name the state objects
    m_appStateMachine       = new QStateMachine(this);
    m_normalOperationState  = new QState(m_appStateMachine);
    m_normalOperationState->setObjectName("NormalOperationState");
    m_ncWriteSyncState      = new QState(m_appStateMachine);
    m_ncWriteSyncState->setObjectName("NewContentWriteSyncState");
    m_ncWaitSyncState       = new QState(m_appStateMachine);
    m_ncWaitSyncState->setObjectName("NewContentWaitSyncState");
    m_sendNewContentState   = new QState(m_appStateMachine);
    m_sendNewContentState->setObjectName("SendNewContentState");

    m_rtWriteSyncState      = new QState(m_appStateMachine);
    m_rtWriteSyncState->setObjectName("ResetTagWriteSyncState");
    m_rtWaitSyncState       = new QState(m_appStateMachine);
    m_rtWaitSyncState->setObjectName("ResetTagWaitSyncState");
    m_resetTagState         = new QState(m_appStateMachine);
    m_resetTagState->setObjectName("ResetTagState");

    /// Construct custom transition objects
    m_newContentSentTransition          = new NewContentSentTransition(this, commStateMachine);
    m_allNewContentSentTransition       = new AllNewContentSentTransition(this, commStateMachine);
    m_tagResetToNewContentTransition    = new TagResetToNewContentTransition(this, commStateMachine);
    m_tagResetToNormalStateTransition   = new TagResetToNormalStateTransition(this, commStateMachine);

    m_contentList = contentList;
    m_commStateMachine = commStateMachine;
    m_tempContentList = tempContentList;

    m_uploadedRevision = 0;
    m_contentTransmissionCount = 0;
    m_maxContentTransmissionCycles = 2;

    QObject::connect(m_normalOperationState, SIGNAL(entered()), this, SLOT(enteredNormalOperationState()));
    m_normalOperationState->addTransition(m_contentList, SIGNAL(newContentAdded()), m_ncWriteSyncState);
    m_normalOperationState->addTransition(m_commStateMachine, SIGNAL(tagsToReset()), m_rtWriteSyncState);

    /// New content transitions
    QObject::connect(m_ncWriteSyncState, SIGNAL(entered()), this, SLOT(enteredWriteSyncState()));
    QObject::connect(m_ncWriteSyncState, SIGNAL(exited()), this, SLOT(exitedWriteSyncState()));
    m_ncWriteSyncState->addTransition(parent(), SIGNAL(syncWritten()), m_ncWaitSyncState);
    m_ncWriteSyncState->addTransition(this, SIGNAL(resetStateMachine()), m_normalOperationState);

    QObject::connect(m_ncWaitSyncState, SIGNAL(entered()), this, SLOT(enteredWaitSyncState()));
    QObject::connect(m_ncWaitSyncState, SIGNAL(exited()), this, SLOT(exitedWaitSyncState()));
    m_ncWaitSyncState->addTransition(parent(), SIGNAL(syncSent()), m_sendNewContentState);
    m_ncWaitSyncState->addTransition(this, SIGNAL(resetStateMachine()), m_normalOperationState);

    m_allNewContentSentTransition->setTargetState(m_normalOperationState);
    m_sendNewContentState->addTransition(m_newContentSentTransition);
    m_sendNewContentState->addTransition(m_allNewContentSentTransition);
    m_sendNewContentState->addTransition(this, SIGNAL(resetStateMachine()), m_normalOperationState);
    m_sendNewContentState->addTransition(m_commStateMachine, SIGNAL(tagsToReset()), m_resetTagState);

    /// Reset tag transitions
    QObject::connect(m_rtWriteSyncState, SIGNAL(entered()), this, SLOT(enteredWriteSyncState()));
    QObject::connect(m_rtWriteSyncState, SIGNAL(exited()), this, SLOT(exitedWriteSyncState()));
    m_rtWriteSyncState->addTransition(parent(), SIGNAL(syncWritten()), m_rtWaitSyncState);
    m_rtWriteSyncState->addTransition(this, SIGNAL(resetStateMachine()), m_normalOperationState);

    QObject::connect(m_rtWaitSyncState, SIGNAL(entered()), this, SLOT(enteredWaitSyncState()));
    QObject::connect(m_rtWaitSyncState, SIGNAL(exited()), this, SLOT(exitedWaitSyncState()));
    m_rtWaitSyncState->addTransition(parent(), SIGNAL(syncSent()), m_resetTagState);
    m_rtWaitSyncState->addTransition(this, SIGNAL(resetStateMachine()), m_normalOperationState);

    m_tagResetToNewContentTransition->setTargetState(m_sendNewContentState);
    m_tagResetToNormalStateTransition->setTargetState(m_normalOperationState);
    m_resetTagState->addTransition(this, SIGNAL(resetStateMachine()), m_normalOperationState);
    m_resetTagState->addTransition(m_tagResetToNewContentTransition);
    m_resetTagState->addTransition(m_tagResetToNormalStateTransition);

    m_appStateMachine->setInitialState(m_normalOperationState);
}

void ApplicationStateMachine::setup(ContentList *contentList, DASH7CommunicationStateMachine *commStateMachine, QList<QPair<QList<quint16>,
                                    QMap<quint16, ContentPacket *> > > *tempContentList, const QVariantMap savedData)
{
    m_appStateMachine       = new QStateMachine(this);
    m_normalOperationState  = new QState(m_appStateMachine);
    m_normalOperationState->setObjectName("NormalOperationState");
    m_ncWriteSyncState        = new QState(m_appStateMachine);
    m_ncWriteSyncState->setObjectName("WriteSyncState");
    m_ncWaitSyncState         = new QState(m_appStateMachine);
    m_ncWaitSyncState->setObjectName("WaitSyncState");
    m_sendNewContentState   = new QState(m_appStateMachine);
    m_sendNewContentState->setObjectName("SendNewContentState");

    m_rtWriteSyncState      = new QState(m_appStateMachine);
    m_rtWriteSyncState->setObjectName("ResetTagWriteSyncState");
    m_rtWaitSyncState       = new QState(m_appStateMachine);
    m_rtWaitSyncState->setObjectName("ResetTagWaitSyncState");
    m_resetTagState         = new QState(m_appStateMachine);
    m_resetTagState->setObjectName("ResetTagState");

    m_newContentSentTransition    = new NewContentSentTransition(this, commStateMachine);
    m_allNewContentSentTransition = new AllNewContentSentTransition(this, commStateMachine);
    m_tagResetToNewContentTransition    = new TagResetToNewContentTransition(this, commStateMachine);
    m_tagResetToNormalStateTransition   = new TagResetToNormalStateTransition(this, commStateMachine);

    m_contentList = contentList;
    m_commStateMachine = commStateMachine;
    m_tempContentList = tempContentList;

    if(savedData.contains("UploadedRevision"))
    {
        m_uploadedRevision = savedData.value("UploadedRevision").toInt();
    }
    else
    {
        m_uploadedRevision = 0;
    }

//    if(savedData.contains("HighestSentRevision"))
//    {
//        m_highestSentRevision = savedData.value("HighestSentRevision").toInt();
//    }
//    else
//    {
//        m_highestSentRevision = 0;
//    }

    if(savedData.contains("ContentTransmissionCount"))
    {
        m_contentTransmissionCount = savedData.value("ContentTransmissionCount").toInt();
    }
    else
    {
        m_contentTransmissionCount = 0;
    }

    if(savedData.contains("MaxContentTransmissionCount"))
    {
        m_maxContentTransmissionCycles = savedData.value("MaxContentTransmissionCount").toInt();
    }
    else
    {
        m_maxContentTransmissionCycles = 2;
    }

    QObject::connect(m_normalOperationState, SIGNAL(entered()), this, SLOT(enteredNormalOperationState()));
    m_normalOperationState->addTransition(m_contentList, SIGNAL(newContentAdded()), m_ncWriteSyncState);
    m_normalOperationState->addTransition(m_commStateMachine, SIGNAL(tagsToReset()), m_rtWriteSyncState);

    /// New content transitions
    QObject::connect(m_ncWriteSyncState, SIGNAL(entered()), this, SLOT(enteredWriteSyncState()));
    QObject::connect(m_ncWriteSyncState, SIGNAL(exited()), this, SLOT(exitedWriteSyncState()));
    m_ncWriteSyncState->addTransition(parent(), SIGNAL(syncWritten()), m_ncWaitSyncState);
    m_ncWriteSyncState->addTransition(this, SIGNAL(resetStateMachine()), m_normalOperationState);

    QObject::connect(m_ncWaitSyncState, SIGNAL(entered()), this, SLOT(enteredWaitSyncState()));
    QObject::connect(m_ncWaitSyncState, SIGNAL(exited()), this, SLOT(exitedWaitSyncState()));
    m_ncWaitSyncState->addTransition(parent(), SIGNAL(syncSent()), m_sendNewContentState);
    m_ncWaitSyncState->addTransition(this, SIGNAL(resetStateMachine()), m_normalOperationState);

    m_allNewContentSentTransition->setTargetState(m_normalOperationState);
    m_sendNewContentState->addTransition(m_newContentSentTransition);
    m_sendNewContentState->addTransition(m_allNewContentSentTransition);
    m_sendNewContentState->addTransition(this, SIGNAL(resetStateMachine()), m_normalOperationState);
    m_sendNewContentState->addTransition(m_commStateMachine, SIGNAL(tagsToReset()), m_resetTagState);


    /// Reset tag transitions
    QObject::connect(m_rtWriteSyncState, SIGNAL(entered()), this, SLOT(enteredWriteSyncState()));
    QObject::connect(m_rtWriteSyncState, SIGNAL(exited()), this, SLOT(exitedWriteSyncState()));
    m_rtWriteSyncState->addTransition(parent(), SIGNAL(syncWritten()), m_rtWaitSyncState);
    m_rtWriteSyncState->addTransition(this, SIGNAL(resetStateMachine()), m_normalOperationState);

    QObject::connect(m_rtWaitSyncState, SIGNAL(entered()), this, SLOT(enteredWaitSyncState()));
    QObject::connect(m_rtWaitSyncState, SIGNAL(exited()), this, SLOT(exitedWaitSyncState()));
    m_rtWaitSyncState->addTransition(parent(), SIGNAL(syncSent()), m_resetTagState);
    m_rtWaitSyncState->addTransition(this, SIGNAL(resetStateMachine()), m_normalOperationState);

    m_tagResetToNewContentTransition->setTargetState(m_sendNewContentState);
    m_tagResetToNormalStateTransition->setTargetState(m_normalOperationState);
    m_resetTagState->addTransition(this, SIGNAL(resetStateMachine()), m_normalOperationState);
    m_resetTagState->addTransition(m_tagResetToNewContentTransition);
    m_resetTagState->addTransition(m_tagResetToNormalStateTransition);

    /// Set the state according to the saved data
    if(savedData.contains("CurrentState"))
    {
        if(savedData.value("CurrentState") == m_normalOperationState->objectName())
        {
            m_appStateMachine->setInitialState(m_normalOperationState);
        }
//        else
//        {
//            /// Not in normal operation state, go to Write Sync state. We can't go to any other state because the D7CommStateMachine state is not saved to disk.
//            m_appStateMachine->setInitialState(m_ncWriteSyncState);
//        }
        else if(savedData.value("CurrentState") == m_ncWriteSyncState->objectName())
        {
            /// Not in normal operation state, go to Write Sync state. We can't go to any other state because the D7CommStateMachine state is not saved to disk.
            m_appStateMachine->setInitialState(m_ncWriteSyncState);
        }
        else if(savedData.value("CurrentState") == m_ncWaitSyncState->objectName())
        {
            /// Not in normal operation state, go to Write Sync state. We can't go to any other state because the D7CommStateMachine state is not saved to disk.
            m_appStateMachine->setInitialState(m_ncWriteSyncState);
        }
        else if(savedData.value("CurrentState") == m_sendNewContentState->objectName())
        {
            /// Not in normal operation state, go to Write Sync state. We can't go to any other state because the D7CommStateMachine state is not saved to disk.
            m_appStateMachine->setInitialState(m_ncWriteSyncState);
        }
    }
    else
    {
        /// No state information in the saved file, default to normaloperationstate
        m_appStateMachine->setInitialState(m_normalOperationState);
    }
}

QVariantMap ApplicationStateMachine::toMap() const
{
    QVariantMap map;
    map.insert("UploadedRevision", m_uploadedRevision);
    map.insert("ContentTransmissionCount", m_contentTransmissionCount);
    map.insert("MaxContentTransmissionCount", m_maxContentTransmissionCycles);

    QList<QAbstractState*> states = m_appStateMachine->configuration().toList();
    /// There should always be only one active state, so saving just the first state in the list _should_ be ok
    if(!states.isEmpty())
    {
        map.insert("CurrentState", states.first()->objectName());
    }

    return map;
}

void ApplicationStateMachine::enteredNormalOperationState()
{
    if(!m_start)
    {
        /// Don't save the data when we first enter this state
        ((SC1_Core*)parent())->saveControllerData();
    }
    else m_start = false;

    /// request tag listen bit off
    m_commStateMachine->requestTagListenOff();

    //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "AppStateMachine entered normal operation state";
    /// Check if there is any content in the m_tempContentList, and if there is put it in the m_contentList and go to waitSyncState
    if(!m_tempContentList->isEmpty())
    {
        QPair<QList<quint16>,
              QMap<quint16, ContentPacket*> > revisionListContentPair;

        bool retval = false;
        do  /// Do this until addContent returns true or m_tempContentList is empty
        {
            revisionListContentPair = m_tempContentList->takeFirst();
            m_contentList->deleteObsoleteContent(revisionListContentPair.first);
            retval = m_contentList->addContent(revisionListContentPair.second);  /// m_contentList will emit the signal that causes the state change if the content was new
        } while(!retval && !m_tempContentList->isEmpty());
    }
}

void ApplicationStateMachine::enteredWriteSyncState()
{
    //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "AppStateMachine entered write sync state";
    m_commStateMachine->requestTagListenOn();
}

void ApplicationStateMachine::exitedWriteSyncState()
{
    m_commStateMachine->setRevisionToSend(m_uploadedRevision + 1);
}

void ApplicationStateMachine::enteredWaitSyncState()
{
    //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "AppStateMachine entered wait sync state";
}

void ApplicationStateMachine::exitedWaitSyncState()
{
    m_contentTransmissionCount = 0;
    //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "AppStateMachine entered send new content state";
}

void ApplicationStateMachine::reset()
{
    m_contentTransmissionCount = 0;
    m_uploadedRevision = 0;
//    m_highestSentRevision = 0;
    emit resetStateMachine();
    //    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "AppStateMachine resetState signal emitted";
}

