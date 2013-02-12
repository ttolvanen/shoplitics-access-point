#include "applicationstatemachine.h"

ApplicationStateMachine::ApplicationStateMachine(SC1_Core *core) : QObject(core)
{
    m_start = true;
}

void ApplicationStateMachine::setup(ContentList *contentList, DASH7CommunicationStateMachine *commStateMachine, QList<QPair<QList<quint16>,
                                    QMap<quint16, ContentPacket *> > > *tempContentList)
{
    m_appStateMachine       = new QStateMachine(this);
    m_normalOperationState  = new QState(m_appStateMachine);
    m_normalOperationState->setObjectName("NormalOperationState");
    m_writeSyncState        = new QState(m_appStateMachine);
    m_writeSyncState->setObjectName("WriteSyncState");
    m_waitSyncState         = new QState(m_appStateMachine);
    m_waitSyncState->setObjectName("WaitSyncState");
    m_sendNewContentState   = new QState(m_appStateMachine);
    m_sendNewContentState->setObjectName("SendNewContentState");

    m_newContentSentTransition    = new NewContentSentTransition(this, commStateMachine);
    m_allNewContentSentTransition = new AllNewContentSentTransition(this, commStateMachine);

    m_contentList = contentList;
    m_commStateMachine = commStateMachine;
    m_tempContentList = tempContentList;

    m_uploadedRevision = 0;
//    m_highestSentRevision = 0;
    m_contentTransmissionCount = 0;
    m_maxContentTransmissionCycles = 2;

    QObject::connect(m_normalOperationState, SIGNAL(entered()), this, SLOT(enteredNormalOperationState()));
    m_normalOperationState->addTransition(m_contentList, SIGNAL(newContentAdded()), m_writeSyncState);

    QObject::connect(m_writeSyncState, SIGNAL(entered()), this, SLOT(enteredWriteSyncState()));
    QObject::connect(m_writeSyncState, SIGNAL(exited()), this, SLOT(exitedWriteSyncState()));
    m_writeSyncState->addTransition(parent(), SIGNAL(syncWritten()), m_waitSyncState);
    m_writeSyncState->addTransition(this, SIGNAL(resetState()), m_normalOperationState);

    QObject::connect(m_waitSyncState, SIGNAL(entered()), this, SLOT(enteredWaitSyncState()));
    QObject::connect(m_waitSyncState, SIGNAL(exited()), this, SLOT(exitedWaitSyncState()));
    m_waitSyncState->addTransition(parent(), SIGNAL(syncSent()), m_sendNewContentState);
    m_waitSyncState->addTransition(this, SIGNAL(resetState()), m_normalOperationState);

    m_allNewContentSentTransition->setTargetState(m_normalOperationState);
    m_sendNewContentState->addTransition(m_newContentSentTransition);
    m_sendNewContentState->addTransition(m_allNewContentSentTransition);
    m_sendNewContentState->addTransition(this, SIGNAL(resetState()), m_normalOperationState);

    m_appStateMachine->setInitialState(m_normalOperationState);
}

void ApplicationStateMachine::setup(ContentList *contentList, DASH7CommunicationStateMachine *commStateMachine, QList<QPair<QList<quint16>,
                                    QMap<quint16, ContentPacket *> > > *tempContentList, const QVariantMap savedData)
{
    m_appStateMachine       = new QStateMachine(this);
    m_normalOperationState  = new QState(m_appStateMachine);
    m_normalOperationState->setObjectName("NormalOperationState");
    m_writeSyncState        = new QState(m_appStateMachine);
    m_writeSyncState->setObjectName("WriteSyncState");
    m_waitSyncState         = new QState(m_appStateMachine);
    m_waitSyncState->setObjectName("WaitSyncState");
    m_sendNewContentState   = new QState(m_appStateMachine);
    m_sendNewContentState->setObjectName("SendNewContentState");

    m_newContentSentTransition    = new NewContentSentTransition(this, commStateMachine);
    m_allNewContentSentTransition = new AllNewContentSentTransition(this, commStateMachine);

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
    m_normalOperationState->addTransition(m_contentList, SIGNAL(newContentAdded()), m_writeSyncState);

    QObject::connect(m_writeSyncState, SIGNAL(entered()), this, SLOT(enteredWriteSyncState()));
    QObject::connect(m_writeSyncState, SIGNAL(exited()), this, SLOT(exitedWriteSyncState()));
    m_writeSyncState->addTransition(parent(), SIGNAL(syncWritten()), m_waitSyncState);
    m_writeSyncState->addTransition(this, SIGNAL(resetState()), m_normalOperationState);

    QObject::connect(m_waitSyncState, SIGNAL(entered()), this, SLOT(enteredWaitSyncState()));
    QObject::connect(m_waitSyncState, SIGNAL(exited()), this, SLOT(exitedWaitSyncState()));
    m_waitSyncState->addTransition(parent(), SIGNAL(syncSent()), m_sendNewContentState);
    m_waitSyncState->addTransition(this, SIGNAL(resetState()), m_normalOperationState);

    m_allNewContentSentTransition->setTargetState(m_normalOperationState);
    m_sendNewContentState->addTransition(m_newContentSentTransition);
    m_sendNewContentState->addTransition(m_allNewContentSentTransition);
    m_sendNewContentState->addTransition(this, SIGNAL(resetState()), m_normalOperationState);

    /// Set the state according to the saved data
    if(savedData.contains("CurrentState"))
    {
        if(savedData.value("CurrentState") == m_normalOperationState->objectName())
        {
            m_appStateMachine->setInitialState(m_normalOperationState);
        }
        else
        {
            /// Not in normal operation state, go to Write Sync state. We can't go to any other state because the D7CommStateMachine state is not saved to disk.
            m_appStateMachine->setInitialState(m_writeSyncState);
        }
//    else if(savedData.value("CurrentState") == m_writeSyncState->objectName())
//    {
//        m_appStateMachine->setInitialState(m_writeSyncState);
//    }
//    else if(savedData.value("CurrentState") == m_waitSyncState->objectName())
//    {
//        m_appStateMachine->setInitialState(m_waitSyncState);
//    }
//    else if(savedData.value("CurrentState") == m_sendNewContentState->objectName())
//    {
//        m_appStateMachine->setInitialState(m_sendNewContentState);
//    }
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
//    map.insert("HighestSentRevision", m_highestSentRevision);
    map.insert("ContentTransmissionCount", m_contentTransmissionCount);
    map.insert("MaxContentTransmissionCount", m_maxContentTransmissionCycles);

    QList<QAbstractState*> states = m_appStateMachine->configuration().toList();
    /// There should always be only one active state, so saving just the first state in the list _should_ be ok
    if(!states.isEmpty())
    {
        map.insert("CurrentState", states.first()->objectName());
    }
//    foreach(QAbstractState *state, states)
//    {
//        map.insert("CurrentState", state->objectName());
//    }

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

    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "AppStateMachine entered normal operation state";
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
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "AppStateMachine entered write sync state";
    m_commStateMachine->requestTagListenOn();
}

void ApplicationStateMachine::exitedWriteSyncState()
{
    m_commStateMachine->setRevisionToSend(m_uploadedRevision + 1);
}

void ApplicationStateMachine::enteredWaitSyncState()
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "AppStateMachine entered wait sync state";
}

void ApplicationStateMachine::exitedWaitSyncState()
{
    m_contentTransmissionCount = 0;
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "AppStateMachine entered send new content state";
}

void ApplicationStateMachine::reset()
{
    m_contentTransmissionCount = 0;
    m_uploadedRevision = 0;
//    m_highestSentRevision = 0;
    emit resetState();
    //    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" <<  "AppStateMachine resetState signal emitted";
}

