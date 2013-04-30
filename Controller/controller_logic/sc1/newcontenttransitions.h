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

protected:
    bool eventTest(QEvent *e);

    void onTransition(QEvent *event);

    ApplicationStateMachine *m_appStateMachine;
    DASH7CommunicationStateMachine *m_commStateMachine;
};

class AllNewContentSentTransition : public QSignalTransition
{
public:
    AllNewContentSentTransition(ApplicationStateMachine *app, DASH7CommunicationStateMachine *comm);

protected:
    bool eventTest(QEvent *e);

    void onTransition(QEvent *event);

    ApplicationStateMachine *m_appStateMachine;
    DASH7CommunicationStateMachine *m_commStateMachine;
};

class TagResetToNewContentTransition : public QSignalTransition
{
public:
    TagResetToNewContentTransition(ApplicationStateMachine *app, DASH7CommunicationStateMachine *comm);

protected:
    bool eventTest(QEvent *e);

    ApplicationStateMachine *m_appStateMachine;
};

class TagResetToNormalStateTransition : public QSignalTransition
{
public:
    TagResetToNormalStateTransition(ApplicationStateMachine *app, DASH7CommunicationStateMachine *comm);

protected:
    bool eventTest(QEvent *e);

    ApplicationStateMachine *m_appStateMachine;
};

#endif // NEWCONTENTTRANSITIONS_H
