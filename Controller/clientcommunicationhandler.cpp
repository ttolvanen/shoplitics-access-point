#include "clientcommunicationhandler.h"

ClientCommunicationHandler::ClientCommunicationHandler(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                                                       DASH7Server *server, DisplayDevice *disp, QObject *parent) :
    QObject(parent)
{
    m_comm              = comm;
    m_endpoint          = endpoint;
    m_client            = client;
    m_server            = server;
    m_disp              = disp;
    m_pendingAction     = NULL;
    m_defaultTagParams  = NULL;
}

// /// @deprecated Use newActions slot
void ClientCommunicationHandler::newActions(QList<Action *> newActions)
{
    for(int i = 0; i < newActions.count(); i++)
    {
        /// @todo Check action type. AP Actions are stored in their own queue!
        bool ok = false;
        quint64 uid = newActions.at(i)->targetID().toULongLong(&ok, 16);
        if(!ok) continue;   /// Conversion to quint64 failed (probably an AP Action), start next loop iteration

        if(!m_tags.contains(uid))
        {
            /// New tag, add it to the tag list
            Tag* tag = new Tag(uid, m_endpoint, m_comm);
//            tag->moveToThread(QThread::currentThread());
            /// Connect deleteActionFromBackend signal
            QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SIGNAL(actionDone(QString)));
            m_tags.insert(uid, tag);
        }
        /// Add the new Action to the tag's Action list
        /// Return value specifies if it was added successfully
        if(m_tags.value(uid)->addNewAction(newActions.at(i)))
        {
            /// Set interface objects
            newActions.at(i)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_server, m_disp);
            // /// Move Action object to this thread
            // /// @todo Should the Action objects be constructed here and not in the BackendRESTCommunication class when they are received from the backend. Then we wouldn't have to do this thread switching thing here.
//            newActions.at(i)->moveToThread(QThread::currentThread());
            /// Action is removed from the new Actions list because all of its contents (i.e. duplicate Actions) are deleted at the end of this method
            newActions.takeAt(i);
        }
    }

    /// Delete all duplicate actions
    qDeleteAll(newActions);
    /// Delete the QList itself
//    delete newActions;
}

void ClientCommunicationHandler::newActions(const QVariant &actionsJSON)
{
//    QVariantList isfbWriteActions   = actionsJSON.toMap()["ISFBWriteAction"].toList();
//    QVariantList imageChangeActions = actionsJSON.toMap()["ImageChangeAction"].toList();

    QVariantList actions = actionsJSON.toMap()["ISFBWriteAction"].toList();
    actions.append(actionsJSON.toMap()["ImageChangeAction"].toList());

    foreach(QVariant a, actions)
    {
        Action *action;
        switch(a.toMap().value("ActionType").toInt())
        {
            case 0: /// ImageChangeAction
            action = new ImageChangeAction(a.toMap());
            break;

            case 1: /// ISFBWriteAction
            action = new ISFBWriteAction(a.toMap());
            break;

            default: /// Unknown Action, ignore it
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown or unsupported Action received from backend. Ignoring";
            continue;
        }

        if(!m_tags.contains(action->targetID().toULongLong(NULL, 16)))
        {
            /// New tag, add it to the tag list
            Tag* tag = new Tag(action->targetID().toULongLong(NULL, 16), m_endpoint, m_comm);
//            tag->moveToThread(QThread::currentThread());
            /// Connect deleteActionFromBackend signal
            QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SIGNAL(deleteActionFromBackend(QString)));
            m_tags.insert(action->targetID().toULongLong(NULL, 16), tag);
        }
        /// Add the new Action to the tag's Action list
        /// Return value specifies if it was added successfully
        if(m_tags.value(action->targetID().toULongLong(NULL, 16))->addNewAction(action))
        {
            /// Set interface objects
            action->setInterfaceObjects(m_comm, m_client, m_endpoint, m_server, m_disp);
            /// Move Action object to this thread
//            action->moveToThread(QThread::currentThread());
        }
    }

//    /// @todo There should only be one foreach (or some other) loop for all actions
//    foreach(QVariant a, isfbWriteActions)
//    {
//        ISFBWriteAction *action = new ISFBWriteAction(a.toMap());

//        if(!m_tags.contains(action->targetID().toULongLong(NULL, 16)))
//        {
//            /// New tag, add it to the tag list
//            Tag* tag = new Tag(action->targetID().toULongLong(NULL, 16), m_endpoint, m_comm);
////            tag->moveToThread(QThread::currentThread());
//            /// Connect deleteActionFromBackend signal
//            QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SIGNAL(deleteActionFromBackend(QString)));
//            m_tags.insert(action->targetID().toULongLong(NULL, 16), tag);
//        }
//        /// Add the new Action to the tag's Action list
//        /// Return value specifies if it was added successfully
//        if(m_tags.value(action->targetID().toULongLong(NULL, 16))->addNewAction(action))
//        {
//            /// Set interface objects
//            action->setInterfaceObjects(m_comm, m_client, m_endpoint, m_server, m_disp);
//            /// Move Action object to this thread
////            /// @todo Should the Action objects be constructed here and not in the BackendRESTCommunication class when they are received from the backend. Then we wouldn't have to do this thread switching thing here.
//            action->moveToThread(QThread::currentThread());
//            /// Action is removed from the new Actions list because all of its contents (i.e. duplicate Actions) are deleted at the end of this method
////            newActions.takeAt(i);
//        }
//    }

//    foreach(QVariant a, imageChangeActions)
//    {
//        ImageChangeAction *action = new ImageChangeAction(a.toMap());

//        if(!m_tags.contains(action->targetID().toULongLong(NULL, 16)))
//        {
//            /// New tag, add it to the tag list
//            Tag* tag = new Tag(action->targetID().toULongLong(NULL, 16), m_endpoint, m_comm);
////            tag->moveToThread(QThread::currentThread());
//            /// Connect deleteActionFromBackend signal
//            QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SIGNAL(deleteActionFromBackend(QString)));
//            m_tags.insert(action->targetID().toULongLong(NULL, 16), tag);
//        }
//        /// Add the new Action to the tag's Action list
//        /// Return value specifies if it was added successfully
//        if(m_tags.value(action->targetID().toULongLong(NULL, 16))->addNewAction(action))
//        {
//            /// Set interface objects
//            action->setInterfaceObjects(m_comm, m_client, m_endpoint, m_server, m_disp);
//            /// Move Action object to this thread
////            /// @todo Should the Action objects be constructed here and not in the BackendRESTCommunication class when they are received from the backend. Then we wouldn't have to do this thread switching thing here.
//            action->moveToThread(QThread::currentThread());
//            /// Action is removed from the new Actions list because all of its contents (i.e. duplicate Actions) are deleted at the end of this method
////            newActions.takeAt(i);
//        }
//    }
//    /// @test Start test
//    m_client->test();
}

void ClientCommunicationHandler::messageHandler(const MPipeMessage &receivedMsg)
{
    /// Check if this was an announcement of file message
    if(receivedMsg.DirectiveID() == ALP::DirID_Response && receivedMsg.DirectiveCMD() == ALP::DirCMD_AnnouncementOfFile)
    {
        /// Check if there is already a pending AP action
        if(m_pendingAction != NULL)
        {
            /// @todo Something?
            return;
        }

        MPipe_AnnouncementOfFile *aof = (MPipe_AnnouncementOfFile*)&receivedMsg;
        /// Get tag id
        quint64 uid = aof->getID();
        /// Check if we have this tag in the tag list
        if(m_tags.contains(uid))
        {
            /// Send tag status data to backend
//            emit sendTagRSSIToBackend(uid, aof->getRSSI());
            /// Calculate voltage from received relative value
            float voltage = m_tags.value(uid)->getVoltageBase() * (float)aof->getVoltage();
//            emit sendTagVoltageToBackend(uid, voltage);
//            emit sendTagStatusToBackend(uid, aof->getRSSI(), voltage);

            m_tags.value(uid)->actionHandler();
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Announcement of file message received from an new tag. UID:" << uid;
            /// New tag found, inform backend
//            emit newTagFound(uid);

            /// Add new tag to list
            Tag* tag = new Tag(uid, m_endpoint, m_comm);
            /// Connect deleteActionFromBackend signal
            QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SIGNAL(actionDone(QString)));
            m_tags.insert(uid, tag);

            /// Send tag status data to backend
//            emit sendTagRSSIToBackend(uid, aof->getRSSI());
            /// Calculate voltage from received relative value
            float voltage = tag->getVoltageBase() * (float)aof->getVoltage();
//            emit sendTagVoltageToBackend(uid, voltage);
//            emit sendTagStatusToBackend(uid, aof->getRSSI(), voltage);

            /// Call tag's action handler (just sends endpacket)
            m_tags.value(uid)->actionHandler();
        }
    }
    /// Check if this was a TX Done message
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_TXDone)
    {

    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Message received from DASH7Client interface. DirID:" << receivedMsg.DirectiveID() << " DirCMD:" << receivedMsg.DirectiveCMD();
    }
}


void ClientCommunicationHandler::actionDeletedFromBackend(const QString &actionID)
{
    foreach (Tag *tag, m_tags)
    {
        /// Returns true if this action was in the tag's action queue and it was successfully deleted
        if(tag->removeDoneAction(actionID))
        {
            /// Action IDs are unique(?), no need to continue searching
            return;
        }
    }
}

void ClientCommunicationHandler::updateDefaultTagParameters(QHash<QString, QHash<int, QByteArray> > *defaultTagParams)
{
    if(m_defaultTagParams != NULL)
    {
        delete m_defaultTagParams;
        m_defaultTagParams = defaultTagParams;
    }
}

void ClientCommunicationHandler::apActionDone(const QString &actionID, bool local)
{
    /// Local Actions should be deleted immediately
    if(local)
    {
        this->removeDoneAction(actionID);
    }
    else
    {
        emit actionDone(actionID);
    }
    this->actionHandler();
}

void ClientCommunicationHandler::actionHandler()
{

}

bool ClientCommunicationHandler::removeDoneAction(const QString &actionID)
{
    if(m_apActions.isEmpty()) return true; /// or false?
    else
    {
        /// Find the right Action object in the queue
        for(int i = 0; i < m_apActions.count(); i++)
        {
            if(m_apActions.at(i)->actionID() == actionID)
            {
                /// Action found, check if it is actually done (should always be?), then remove & delete it
                if(m_apActions.at(i)->isDone())
                {
                    delete m_apActions.takeAt(i);
                    return true;
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tried to delete an Action that was not done!";
                    return false;
                }
            }
        }
    }
    /// Action not found
    return false;
}
