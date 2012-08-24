#include "tag.h"

Tag::Tag(const QString &uid, com::agaidi::DASH7Endpoint *endpoint, com::agaidi::BasicCommunication *comm, com::agaidi::DASH7Client *client,
         com::agaidi::DASH7Server *server, com::agaidi::DisplayDevice *display)
{
    m_uid = uid;
    m_endpoint = endpoint;
    m_comm = comm;
    m_client = client;
    m_server = server;
    m_display = display;
    /// @note These default values are for testing
    m_voltageBase   = 3.0 / 0xFF;
    m_displayHeight = 1280;
    m_displayWidth  = 1024;
    m_currentAction = NULL;
}

bool Tag::addNewAction(Action *action)
{
    /// Check if the target ID matches
    if(action->targetID()/*.toULongLong(NULL, 16)*/ != m_uid)
    {
        /// Action is not for this tag!
        return false;
    }

    /// If this is an image upload/change action check the image size
//    if(action->type() == Action::ImageChangeActionType)
//    {
//        if(((ImageChangeAction*)action)->imageHeight() != m_displayHeight ||
//                ((ImageChangeAction*)action)->imageWidth() != m_displayWidth)
//        {
//            /// Image size is wrong
//            /// @todo inform backend!
//            return false;
//        }
//    }

//    /// Check if this is a part of a series of UploadContentActions
//    /// In which case we store it in a temporary list
//    if(action->type() == Action::ContentActionType)
//    {
//        if(((ContentAction*)action)->contentActionType() == ContentAction::UploadContentActionType)
//        {
//            if(((UploadContentAction*)action)->totalPacketNumber() > 1)
//            {
//                if(m_tempActionQueue.isEmpty())
//                {
//                    /// Temp list is empty. Create a new QQueue object and insert the action in it.
//                    QMap<quint16, Action*> temp;
//                    temp.insert(((UploadContentAction*)action)->packetNumber(), action);
//                    m_tempActionQueue.insert(temp);
//                }
//                else
//                {

//                }
//            }
//        }
//    }

    if(!this->hasAction(action->actionID()))
    {
        /// Connect actionDone signal
        QObject::connect(action, SIGNAL(actionDone(QString, bool)), this, SLOT(actionDone(QString, bool)));
        /// Connect uploadRSSI signal
        QObject::connect(action, SIGNAL(uploadRSSI(qint8)), this, SLOT(newRawTagStatus(qint8)));
        /// Connect uploadRawStatus signal
        QObject::connect(action, SIGNAL(uploadRawStatus(qint8,qint16)), this, SLOT(newRawTagStatus(qint8,qint16)));
        /// Connect actionFailed signal
        QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(actionFailed(QString,bool,QString,QString)));

        /// All ok, add new Action to list
//        m_actionQueue.append(action);
        m_actionQueue.insert(action->actionID(), action);
        return true;
    }
    else return false;
}

//void Tag::addNewActions(const QQueue<Action *> &/*actions*/)
//{
    //    m_actionQueue.append(actions);
//}

bool Tag::addNewPriorityAction(Action *action)
{
    /// Check if the target ID matches
    if(action->targetID()/*.toULongLong(NULL, 16)*/ != m_uid)
    {
        /// Action is not for this tag!
        return false;
    }
    /// Check if we already have this Action in the queue
    if(!this->hasAction(action->actionID()))
    {
        /// Connect actionDone signal
        QObject::connect(action, SIGNAL(actionDone(QString, bool)), this, SLOT(actionDone(QString, bool)));
        /// Connect uploadRSSI signal
        QObject::connect(action, SIGNAL(uploadRSSI(qint8)), this, SLOT(newRawTagStatus(qint8)));
        /// Connect uploadRawStatus signal
        QObject::connect(action, SIGNAL(uploadRawStatus(qint8,qint16)), this, SLOT(newRawTagStatus(qint8,qint16)));
        /// Connect actionFailed signal
        QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(actionFailed(QString,bool,QString,QString)));

        m_priorityActionQueue.append(action);
        return true;
    }
    else return false;
}


/// @todo Should we have a separate hasAction method for priorityqueue?
bool Tag::hasAction(const QString &actionID)
{
    foreach (Action *a, m_priorityActionQueue)
    {
        if(a->actionID() == actionID)
        {
            /// Action was already in the list, return true
            return true;
        }
    }

    foreach (Action *a, m_actionQueue)
    {
        if(a->actionID() == actionID)
        {
            /// Action was already in the list, return true
            return true;
        }
    }
    return false;
}

void Tag::actionDone(const QString &actionID, bool local)
{
    /// Reset m_currentAction pointer
    m_currentAction = NULL;
    /// Local Actions should be deleted immediately
    if(local)
    {
        emit releaseCore(m_uid);
        this->removeDoneAction(actionID);
    }
    else
    {
        emit releaseCore(m_uid);
        emit deleteActionFromBackend(actionID);
    }
//    /// Action done, send endpacket!
//    m_comm->setFlags(0x00);
//    m_comm->setFlagMask(0x00);
//    m_endpoint->endPacket(m_uid, false);
//    /// @todo Should this be called after the response to the endpacket is received? (is the response even implemented?)
//    this->actionHandler();
}

void Tag::actionFailed(const QString &actionID, bool local, const QString &failMessage, const QString &actionDetails)
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "An action has failed!";
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING! Fail handling not implemented fully yet!";
    m_currentAction = NULL;
    emit releaseCore(m_uid);

    if(local)
    {
        emit tagEvent(m_uid, Client::ErrorEvent, "Action created in AP failed:" + failMessage, actionDetails);
    }
    else
    {
        emit tagEvent(m_uid, Client::ErrorEvent, "Action " + actionID + "failed:" + failMessage, actionDetails);
    }
}

bool Tag::hasUndoneActions() const
{
    /// Check if there already is a running Action
    if(m_currentAction != NULL)
    {
        return true;
    }

    foreach (Action *a, m_priorityActionQueue)
    {
        if(!a->isDone())
        {
            return true;
        }
    }

    foreach (Action *a, m_actionQueue)
    {
        if(!a->isDone())
        {
            return true;
        }
    }
    return false;
}

void Tag::actionHandler()
{
    /// Check if there already is a running Action
    /// @note this might cause problems in other cases than ES(?)
    if(m_currentAction == NULL)
    {
        /// First we check the priorityqueue
        foreach (Action *a, m_priorityActionQueue)
        {
            /// @todo Should the undone actions be stored in another queue?
            /// Get the next undone action
            if(!a->isDone())
            {
    //            m_comm->setFlags(0x80);
    //            m_comm->setFlagMask(0x80);
                /// Set the m_currentAction pointer
                m_currentAction = a;
                /// Run the action
                a->run();
                return;
            }
        }

        /// Check if there are any undone Actions
        foreach (Action *a, m_actionQueue)
        {
            /// @todo Should the undone actions be stored in another queue?
            /// Get the next undone action
            if(!a->isDone())
            {
    //            m_comm->setFlags(0x80);
    //            m_comm->setFlagMask(0x80);
                /// Set the m_currentAction pointer
                m_currentAction = a;
                /// Run the action
                a->run();
                return;
            }
        }
    }
//    /// All actions done, send endpacket!
//    /// @todo Connect callback(?)
//    m_comm->setFlags(0x00);
//    m_comm->setFlagMask(0x00);
//    m_endpoint->endPacket(m_uid, false);
}

bool Tag::removeDoneAction(const QString &actionID)
{
    bool retval = false;
//    if(!m_actionQueue.isEmpty()) return true; /// or false?
//    else
//    {
        /// Find the right Action object in the queue
//        for(int i = 0; i < m_actionQueue.count(); i++)
        foreach(Action *a, m_actionQueue)
        {
//            if(m_actionQueue.at(i)->actionID() == actionID)
            if(a->actionID() == actionID)
            {
                /// Action found, check if it is actually done (should always be?), then remove & delete it
//                if(m_actionQueue.at(i)->isDone())
                if(a->isDone())
                {
                    /// Can't remove stuff from the QMap inside the foreach-loop
//                    delete m_actionQueue.takeAt(i);
//                    return true;
                    retval = true;
                    break;
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tried to delete an Action that was not done!";
//                    return false;
                    retval = false;
                    break;
                }
            }
        }
//    }

    /// Check if the action was found and it was done
    if(retval)
    {
        delete m_actionQueue.take(actionID);
        /// Action was found, we can return
        return retval;
    }
    int i = 0;
    /// Action was not in the normal actionqueue, check priorityqueue
//    if(!m_priorityActionQueue.isEmpty())
//    {
//        foreach(Action *a, m_priorityActionQueue)
        for(; i<m_priorityActionQueue.length(); i++)
        {
//            if(m_actionQueue.at(i)->actionID() == actionID)
            if(m_priorityActionQueue.at(i)->actionID() == actionID)
            {
                /// Action found, check if it is actually done (should always be?), then remove & delete it
//                if(m_actionQueue.at(i)->isDone())
                if(m_priorityActionQueue.at(i)->isDone())
                {
                    /// Can't remove stuff from the QList inside the foreach-loop
//                    delete m_actionQueue.takeAt(i);
//                    return true;
                    retval = true;
                    break;
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tried to delete an Action that was not done!";
//                    return false;
                    retval = false;
                    break;
                }
            }
        }
//    }

    /// Check if the action was found and it was done
    if(retval)
    {
        delete m_priorityActionQueue.takeAt(i);
    }

    return retval;
//    /// Action not found
    //    return false;
}

void Tag::newRawTagStatus(qint8 rssi, qint16 rawVoltage)
{
    /// Check if we got just the rssi value
    if(rawVoltage < 0)
    {
        emit updateTagRSSI(m_uid, rssi);
    }
    else
    {
        emit updateTagStatus(m_uid, rssi, m_voltageBase * rawVoltage);
    }
}

//void TT_Tag::actionHandler()
//{
////    if(!this->hasUndoneActions())
////    {
////        /// @todo Check m_tempActionQueue for comple
////    }

//    foreach (Action *a, m_actionQueue)
//    {
//        /// @todo Should the undone actions be stored in another queue?
//        /// Get the next undone action
//        if(!a->isDone())
//        {
////            m_comm->setFlags(0x80);
////            m_comm->setFlagMask(0x80);
//            /// Run the action
//            a->run();
//            idle = false;
//            return;
//        }
//    }
//    /// All actions done, check idle-variable to see if we need to send an endpacket
//    /// @todo Connect callback(?)
//    m_comm->setFlags(0x00);
//    m_comm->setFlagMask(0x00);
//    m_endpoint->endPacket(m_uid, false);
//}

//void ES_Tag::announcementOfFile(MPipe_AnnouncementOfFile *aof)
//{
//    /// Get AoF data
//    /// @note Could we just pass these values instead of doing this twice (once in the Core messageHandler and again here?)
//    QByteArray aofData;
//    quint8     fileID;
//    quint8     offset;
//    if(!aof->getPayloadData(fileID, offset, aofData))
//    {
//        /// Failed to extract AoF data from message (erroneous message?). Ignore message
////        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Erroneous Announcement of file message received from tag UID:" << QString::number(aof->getID(), 16).toUpper() << "Ignoring";
//        return;
//    }

//    /// Check file ID
//    if(fileID == 0x20)
//    {
//        /// Check current Action type
//        if(m_currentAction->type() == Action::ContentActionType)
//        {
//            if(((ContentAction*)m_currentAction)->contentActionType() == ContentAction::UploadAndShowContentActionType)
//            {
//                /// Check flags
//                if((aofData.data()[0] & 0x33) == 0x03)
//                {
//                    /// Action is done
//                    m_currentAction->endPacketResult(true);
//                }
//                else
//                {
//                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "UploadAndShowContentAction failed!";
//                    m_currentAction->endPacketResult(false);
//                }
//            }
//        }
//    }
//}

//void ES_Tag::statusTimeout()
//{
//    /// Create new ISFBAction action
//    QMap<quint8, QByteArray> temp;
//    temp.insert(0x20, QByteArray());
//    ISFBAction *action = new ISFBAction(m_uid, temp, 0);
//    /// Connect actionDone signal
//    QObject::connect(action, SIGNAL(actionDone(QString, bool)), this, SLOT(actionDone(QString, bool)));
//    /// Connect uploadRSSI signal
//    QObject::connect(action, SIGNAL(uploadRSSI(qint8)), this, SLOT(newRawTagStatus(qint8)));
//    /// Connect uploadRawStatus signal
//    QObject::connect(action, SIGNAL(uploadRawStatus(qint8,qint16)), this, SLOT(newRawTagStatus(qint8,qint16)));
//    action->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display, m_server);
//    action->setRemote(true);
//    action->setSyncTrain(true);
//    m_actionQueue.insertMulti(0, action);
//    this->actionHandler();
//}
