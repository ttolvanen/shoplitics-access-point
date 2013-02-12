#ifndef APPLICATIONSTATEMACHINE_H
#define APPLICATIONSTATEMACHINE_H

#include <QObject>
#include <QStateMachine>
#include "sc1/dash7communicationstatemachine.h"
#include "sc1/sc1_core.h"
#include "sc1/contentlist.h"
#include "sc1/newcontenttransitions.h"
#include "actions/contentactions.h"

class SC1_Core;
class NewContentSentTransition;
class AllNewContentSentTransition;

class ApplicationStateMachine : public QObject
{
    Q_OBJECT
    /// Why can't we all just be friends?
    friend class NewContentSentTransition;
    friend class AllNewContentSentTransition;
    friend class SC1_Core;
    friend class DASH7CommunicationStateMachine;

public:
    explicit ApplicationStateMachine(SC1_Core *core);
    void setup(ContentList *contentList, DASH7CommunicationStateMachine *commStateMachine,
               QList<QPair<QList<quint16>, QMap<quint16, ContentPacket*> > > *tempContentList);

    void setup(ContentList *contentList, DASH7CommunicationStateMachine *commStateMachine,
               QList<QPair<QList<quint16>, QMap<quint16, ContentPacket*> > > *tempContentList,
               const QVariantMap savedData);

    QVariantMap toMap() const;

signals:
    void resetState();
    
public slots:
    void enteredNormalOperationState();

    void enteredWriteSyncState();
    void exitedWriteSyncState();

    void enteredWaitSyncState();
    void exitedWaitSyncState();

    void start() { m_appStateMachine->start(); }

    void reset();

    void setMaxContentTransmissionCycles(quint32 count) { m_maxContentTransmissionCycles = count; }

private:
    DASH7CommunicationStateMachine *m_commStateMachine;
    ContentList *m_contentList;
    QList<QPair<QList<quint16>, QMap<quint16, ContentPacket*> > > *m_tempContentList;

    QStateMachine *m_appStateMachine;
    QState *m_normalOperationState;
    QState *m_writeSyncState;
    QState *m_waitSyncState;
    QState *m_sendNewContentState;
    NewContentSentTransition    *m_newContentSentTransition;
    AllNewContentSentTransition *m_allNewContentSentTransition;
    
    int m_uploadedRevision;
//    int m_highestSentRevision;      /// Represents the last sent revision number that we have sent in one new content sending "cycle" (Unused?)
    quint32 m_contentTransmissionCount;
    quint32 m_maxContentTransmissionCycles;

    bool m_start;
};

#endif // APPLICATIONSTATEMACHINE_H
