#include "backendcommunicationhandler.h"

#define STARTUP_TIMEOUT         5000
#define BACKEND_QUERY_TIMEOUT   20000


BackendCommunicationHandler::BackendCommunicationHandler(QObject *parent) :
    QObject(parent)
{
    m_setupDone = false;
//    m_runningAction = NULL;
}


BackendCommunicationHandler::BackendCommunicationHandler(quint64 apID, BackendRESTConnection *backend, QObject *parent) : QObject(parent)
{
    m_setupDone = false;
    m_apID = apID;
//    m_runningAction = NULL;
    m_backend = backend;

    m_backendTimer = new QTimer(this);
    QObject::connect(m_backendTimer, SIGNAL(timeout()), this, SLOT(backendCommunication()), Qt::QueuedConnection);
//    m_backendTimer->setSingleShot(true);

    /** @test This timer should be started after the AP settings have been received from backend **/
//    m_backendTimer->start(BACKEND_QUERY_TIMEOUT);
    /** TESTING **/

    m_startupTimer = new QTimer(this);
    QObject::connect(m_startupTimer, SIGNAL(timeout()), this, SLOT(getSettings()));
    /// @test Commented for testing purposes
//    getSettings();
    m_startupTimer->start(STARTUP_TIMEOUT);
}

void BackendCommunicationHandler::setAPSettings(/*settings*/)
{
    m_startupTimer->stop();
    m_setupDone = true;

//    emit putAPSettings(apID, QByteArray());

    /// Start m_backendTimer
    m_backendTimer->start(BACKEND_QUERY_TIMEOUT);
}

void BackendCommunicationHandler::getSettings()
{
    /// Inform backend of new AP
    /// @todo We might not want to do this every time we start the program, for example if the program was rebooted because of an error situation then this is not a new AP
//    while(!m_backend->putAP(m_apID))
//    {
//        Client::SleeperThread::msleep(1000);
//    }

    /// @test These two lines are normally ran only after the AP settings have been received, but the settings are not implemented yet
    m_startupTimer->stop();
    m_backendTimer->start(BACKEND_QUERY_TIMEOUT);

    m_backend->requestToken();
//    emit getAPSettings(m_apID);

//    m_backend->getAPSettings(m_apID);
}

void BackendCommunicationHandler::backendCommunication()
{
    /// Delete done jobs from the BE (jobs are removed from the m_doneActionsList in the actionDeletedFromBackend slot)
//    foreach(Action *a, m_doneActionsList)
    foreach(QString id, m_doneActionsList)
    {
//        emit deleteAPAction(m_apID, a->actionID());
//        m_backend->deleteAPAction(m_apID, a->actionID());
        m_backend->deleteAPAction(m_apID, id);
    }

    /// Request the default tag parameters
    m_backend->getDefaultTagParameters(m_apID);

    /// Should this be done after all the delete responses are received?
//    emit getActionList(m_apID);
    /// Request new Actions
    m_backend->getAPActionQueue(m_apID);
}

void BackendCommunicationHandler::actionDeletedFromBackend(const QString &actionID)
{
    /// Remove deleted action from action list (if it contains the action)
    if(m_doneActionsList.contains(actionID))
    {
        m_doneActionsList.removeAll(actionID);
    }
    /// delete action from the Tag's action list
    emit deleteTagAction(actionID);
}

//void BackendCommunicationHandler::newActionList(QList<Action*> newActions)
//{
//    for(int i = 0; i < newActions.count(); i++)
//    {
//        /// Check if we already have this action in the Action list
//        if(!m_actionList.contains(newActions.at(i)->actionID()))
//        {
//            /// New action, add it to the list and remove it from the new actions list (so it won't be deleted at the end of this method)
//            m_actionList.insert(newActions.at(i)->actionID(), newActions.removeAt(i));
//        }
//    }

//    /// Delete all duplicate actions
//    qDeleteAll(newActions);

    /// Forward new actions to BasicCommunicationHandler
//    emit newActionsToClientHandler(newActions);
    /// Start m_backendTimer
    /// @test commented for testing purposes
//    m_backendTimer->start(BACKEND_QUERY_TIMEOUT);
//}

void BackendCommunicationHandler::actionDone(const QString &actionID)
{
//    emit deleteAPAction(m_apID, actionID);
//    if(!m_backend->deleteAPAction(m_apID, actionID))
//    {
//        /// Failed to send delete request to backend (OAuth token expired)
//        /// Save action to m_doneActionsList and try again later
        if(!m_doneActionsList.contains(actionID))
        {
            m_doneActionsList.append(actionID);
        }
//    }
}

//void BackendCommunicationHandler::actionHandler()
//{

//}

