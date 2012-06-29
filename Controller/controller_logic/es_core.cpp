#include "es_core.h"

ES_Core::ES_Core(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                   BackendRESTConnection *backend, quint64 apID, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, apID, parent)
{
}

void ES_Core::newActionIDs(QMap<QString,QString> actionIDs) //: ControllerCore::newActionIDs(actionIDs)
{
    QList<QString> targetIDs = actionIDs.uniqueKeys();

    foreach(QString targetID, targetIDs)
    {
        if(targetID.toULongLong(NULL, 16) == m_apID)
        {
            /// Target was this AP
            /// Check if there are new actions for this AP in the ActionID list
            QList<QString> apActionIDs = actionIDs.values(targetID);
            foreach(QString id, apActionIDs)
            {
                bool newAction = true;

                foreach(Action *action, m_apActions)
                {
                    if(action->actionID() == id)
                    {
                        newAction = false;
                        break;
                    }
                }
                if(newAction)
                {
//                    emit getAction(id);
                    m_backendRequests.append(m_backend->getAction(m_apID, id));
                }
            }
        }
        else
        {
            /// Target was an device/tag (U)ID
            /// Check if this is a new tag and add it to the list if it is
            if(!m_tags.contains(targetID/*.toULongLong(NULL, 16)*/))
            {
                Tag* tag = new Tag(targetID.toULongLong(NULL, 16), m_endpoint, m_comm);
    //            tag->moveToThread(QThread::currentThread());
                /// Connect deleteActionFromBackend signal
                QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SIGNAL(actionDone(QString)));
                m_tags.insert(targetID/*.toULongLong(NULL, 16)*/, tag);

                /// Since this Tag is new we can safely get all the actions from the backend for it, without checking if they already exist in the tag's Action list (?)
                QList<QString> tagActionIDs = actionIDs.values(targetID);
                foreach(QString id, tagActionIDs)
                {
//                    emit getAction(id);
                    m_backendRequests.append(m_backend->getAction(m_apID, id));
                }
            }
            else
            {
                /// Check if there are new actions for this Tag in the ActionID list
                QList<QString> tagActionIDs = actionIDs.values(targetID);

                foreach(QString id, tagActionIDs)
                {
                    if(!m_tags.value(targetID/*.toULongLong(NULL, 16)*/)->hasAction(id) && this->tempActionTableContainsAction(id, targetID))
                    {
                        m_backendRequests.append(m_backend->getAction(m_apID, id));
                    }
                }
            }
        }
    }

//    /// We must also check that if there are any pending "get action" backend requests for these tags

    /// Check if there are any tags that don't have any pending "get action" backend requests and call their actionHandlers
    /// @todo Can we really call them all at the same time here?
    foreach (QString tagID, m_tags.keys())
    {
        bool ok = true;
        foreach(BackendRESTConnection::RESTRequest *request, m_backendRequests)
        {
            if(request->requestType == BackendRESTConnection::GetAction)
            {
                if(request->parameters.at(1) == tagID)
                {
                    ok = false;
                    /// We can stop searching
                    break;
                }
            }
        }
        if(ok)
        {
            /// @todo Put the actions that are in the tag's tempActionList into its actual actionList before calling the actionHandler
            /// @todo We should probably still query for the actionIDList once before starting the actionHandler?
            /// No pending stuff for this tag, start action handler
            m_tags.value(tagID)->actionHandler();
        }
    }
}

void ES_Core::newAction(const QVariant &actionJSON)
{
    foreach(QVariant a, actionJSON.toMap())
    {
//        qDebug() << a;

        QString targetID = a.toMap().value("TargetDeviceID").toString();

        /// Check if target is this AP
        /// @todo Find out if AP id's are the same format as tag UID's
        if(targetID.toULongLong(NULL, 16) == m_apID)
        {
            foreach (Action *apAction, m_apActions)
            {
                /// Check if we already have this action in the list (we shouldn't have!)
                if(a.toMap().value("ActionID").toString() == apAction->actionID())
                {
                    /// Action was already in the list, return
                    return;
                }
            }

            /// Check if this is a proper accepted action for this type of AP and if it is then construct it
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Warning! AP Action handling are not yet implemented in TT_Controller";
//            if()
//            {

//            }
//            else
//            {
//                /// ERROR
//            }
        }
        else
        {
            Action *action;
            /// Check if this is a proper an accepted action for this type of AP and if it is then construct it
            if(a.toMap().value("ActionType").toInt() == 0)  /// ImageChangeAction
            {
                action = new ImageChangeAction(a.toMap());
                ((ImageChangeAction*)action)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "New image change action";
            }
            else if(a.toMap().value("ActionType").toInt() == 2)  /// IFSBAction (Read/Write)
            {
                /// @todo ISFBAction class is not finished. Finish it!
                action = new ISFBAction(a.toMap());
                ((ISFBAction*)action)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_server);
            }
            else if(a.toMap().value("ActionType").toInt() == 3)  /// ContentAction
            {
                /// Check ContentActionType
                if((ContentAction::ContentActionType)a.toMap().value("ContentActionType").toInt() == ContentAction::ShowScreenActionType)
                {
                    /// Add action to the temporary actions list/table thingy
                    action = new ShowScreenAction(a.toMap());
                    ((ContentAction*)action)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display);
                    /// Check if there is even a queue for this tag in the table
                    if(!m_tempTagActionTable.contains(targetID))
                    {
                        /// Tag wasn't in the table
                        m_tempTagActionTable.insert(targetID, QQueue<QQueue<Action*> >());
                        /// Create a new Queue and append it to the Tag's Queue
                        QQueue<Action*> temp;
                        temp.append(action);
                        m_tempTagActionTable[targetID].append(temp);
                    }
                    else
                    {
                        /// Check if this was a "solitary" ShowScreenAction, in which case we can just add a new Queue in the Tag's Queue
                        if(((ShowScreenAction*)action)->contentSerialNumber() == -1)
                        {
                            QQueue<Action*> temp;
                            temp.append(action);
                            m_tempTagActionTable[targetID].append(temp);
                        }
                        else
                        {
                            /// This ShowScreenAction has (a) related ContentUploadAction(s)

                            /// Check if there is already Queue with this content serial number
                            bool newContent = true;
                            foreach(QQueue<Action*> actionQueue, m_tempTagActionTable.value(targetID))
                            {
                                /// There shouldn't be any empty queues, but let's check anyway
                                if(!actionQueue.isEmpty())
                                {
                                    /// We check the Content serial number of the first Action in the Queue
                                    /// (which can be either a ShowScreenAction or an UploadContentAction hence the ContentActionType check)
                                    if(((ContentAction*)actionQueue.at(0))->contentActionType() == ContentAction::ShowScreenActionType)
                                    {
                                        if(((ShowScreenAction*)actionQueue.at(0))->contentSerialNumber() == ((ShowScreenAction*)action)->contentSerialNumber())
                                        {
                                            /// There was some sort of error, there shouldn't be two ShowScreenActions with the same content serial number (or what?)
                                            /// We ignore this situation at the moment
                                            newContent = false;
                                            break;
                                        }
                                    }
                                    else if(((ContentAction*)actionQueue.at(0))->contentActionType() == ContentAction::UploadContentActionType)
                                    {
                                        if(((UploadContentAction*)actionQueue.at(0))->contentSerialNumber() == ((UploadContentAction*)action)->contentSerialNumber())
                                        {
                                            /// The ShowScreenContent ALWAYS comes after the UploadContentActions (?) so we can just safely append it to the end of the Queue
                                            actionQueue.append(action);
                                            newContent = false;
                                            break;
                                        }
                                    }
                                }
                            }

                            if(newContent)
                            {
                                /// The Action was for new content
                                /// Create a new Queue and append it to the Tag's Queue
                                QQueue<Action*> temp;
                                temp.append(action);
                                m_tempTagActionTable[targetID].append(temp);
                            }
                        }
                    }
                }
                else if((ContentAction::ContentActionType)a.toMap().value("ContentActionType").toInt() == ContentAction::DeleteContentActionType)
                {

                }
                else if((ContentAction::ContentActionType)a.toMap().value("ContentActionType").toInt() == ContentAction::UploadContentActionType)
                {
                    action = new UploadContentAction(a.toMap());
                    ((ContentAction*)action)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display);
                    /// Add action to temporary actions list/table thingy
                    if(!m_tempTagActionTable.contains(targetID))
                    {
                        /// Tag wasn't in the table
                        m_tempTagActionTable.insert(targetID, QQueue<QQueue<Action*> >());
                        /// Create a new Queue and append it to the Tag's Queue
                        QQueue<Action*> temp;
                        temp.append(action);
                        m_tempTagActionTable[targetID].append(temp);
                    }
                    else
                    {
                        /// Check if there is already Queue with this content serial number
                        bool newContent = true;
                        foreach(QQueue<Action*> actionQueue, m_tempTagActionTable.value(targetID))
                        {
                            /// There shouldn't be any empty queues, but let's check anyway
                            if(!actionQueue.isEmpty())
                            {
                                /// We check the Content serial number of the first Action in the Queue
                                /// (which can be either a ShowScreenAction or an UploadContentAction hence the ContentActionType check)
                                if(((ContentAction*)actionQueue.at(0))->contentActionType() == ContentAction::ShowScreenActionType)
                                {
                                    if(((ShowScreenAction*)actionQueue.at(0))->contentSerialNumber() == ((ShowScreenAction*)action)->contentSerialNumber())
                                    {
                                        /// If the first Action was ShowScreenAction then we can safely just prepend the new action in front
                                        /// because the ShowScreenAction should always be the last action (which means it's the only Action in the Queue in this situation)
                                        actionQueue.prepend(action);
                                        newContent = false;
                                        break;
                                    }
                                }
                                else if(((ContentAction*)actionQueue.at(0))->contentActionType() == ContentAction::UploadContentActionType)
                                {
                                    if(((UploadContentAction*)actionQueue.at(0))->contentSerialNumber() == ((UploadContentAction*)action)->contentSerialNumber())
                                    {
                                        /// We found a Queue for this Action. Next we must find the right place in the Queue according to the packet serial number
                                        int i;
                                        for(i = 0; i < actionQueue.length(); i++)
                                        {
                                            /// Again we have to first check the ContentActionType, because fuck yeah bad design!
                                            if(((ContentAction*)actionQueue.at(i))->contentActionType() == ContentAction::UploadContentActionType)
                                            {
                                                if(((UploadContentAction*)actionQueue.at(i))->packetSerialNumber() > ((UploadContentAction*)action)->packetSerialNumber())
                                                {
                                                    actionQueue.insert(i, action);
                                                    /// Get out of the for-loop
                                                    break;
                                                }
                                            }
                                            else
                                            {
                                                /// The Action at "i" was a ShowScreenContent, add new Action in front of it
                                                actionQueue.insert(i, action);
                                                /// Get out of the for-loop
                                                break;
                                            }
                                        }
                                        /// Check if we found a place for the Action in the for-loop
                                        /// If not then append the Action to the list
                                        if(i == actionQueue.length())
                                        {
                                            actionQueue.append(action);
                                        }
                                        newContent = false;
                                        break;
                                    }
                                }
                            }
                        }

                        if(newContent)
                        {
                            /// The Action was for new content
                            /// Create a new Queue and append it to the Tag's Queue
                            QQueue<Action*> temp;
                            temp.append(action);
                            m_tempTagActionTable[targetID].append(temp);
                        }
                    }
                }
                else if((ContentAction::ContentActionType)a.toMap().value("ContentActionType").toInt() == ContentAction::GetContentActionType)
                {
                    /// @note GetContentAction is an AP action not a Tag action, something is wrong if you got in here!
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Unknown or unsupported ContentAction received";
                }
//                continue;
            }
            else
            {
                /// Unsupported Action for this type of Controller, ignore.
//                continue;
            }

//            /// @note This check is probably unnecessary, because this is already done when the action ID list is received
//            if(!m_tags.contains(targetID))
//            {
//                /// New tag, add it to the tag list
//                Tag* tag = new Tag(targetID.toULongLong(NULL, 16), m_endpoint, m_comm);
//    //            tag->moveToThread(QThread::currentThread());
//                /// Connect deleteActionFromBackend signal
//                QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SIGNAL(actionDone(QString)));
//                m_tags.insert(targetID, tag);
//            }


//            /// Add the new Action to the tag's Action list
//            /// Return value specifies if it was added successfully
//            if(m_tags.value(targetID)->addNewAction(action))
//            {
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Action added to tag's list";
//                /// Set interface objects
////                newActions.at(i)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_server, m_disp);
//                // /// Move Action object to this thread
//                // /// @todo Should the Action objects be constructed here and not in the BackendRESTCommunication class when they are received from the backend. Then we wouldn't have to do this thread switching thing here.
//    //            newActions.at(i)->moveToThread(QThread::currentThread());
//                /// Action is removed from the new Actions list because all of its contents (i.e. duplicate Actions) are deleted at the end of this method
////                newActions.takeAt(i);
//            }
//            else
//            {
//                delete action;
//            }
        }
        /// There should only be one action in the QVariant, but we return here just in case anyway
        return;
    }

}


void ES_Core::newActions(const QVariant &actionsJSON)
{
    foreach(QVariant a, actionsJSON.toMap())
    {
//        qDebug() << a;

        QString targetID = a.toMap().value("TargetDeviceID").toString();

        /// Check if target is this AP
        /// @todo Find out if AP id's are the same format as tag UID's
        if(targetID.toULongLong(NULL, 16) == m_apID)
        {
            foreach (Action *apAction, m_apActions)
            {
                /// Check if we already have this action in the list (we shouldn't have!)
                if(a.toMap().value("ActionID").toString() == apAction->actionID())
                {
                    /// Action was already in the list, return
                    return;
                }
            }

            /// Check if this is a proper accepted action for this type of AP and if it is then construct it
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Warning! AP Action handling are not yet implemented in TT_Controller";
//            if()
//            {

//            }
//            else
//            {
//                /// ERROR
//            }
        }
        else
        {
            Action *action;
            /// Check if this is a proper an accepted action for this type of AP and if it is then construct it
            if(a.toMap().value("ActionType").toInt() == 0)  /// ImageChangeAction
            {
                action = new ImageChangeAction(a.toMap());
                ((ImageChangeAction*)action)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "New image change action";
            }
            else if(a.toMap().value("ActionType").toInt() == 2)  /// IFSBAction (Read/Write)
            {
                /// @todo ISFBAction class is not finished. Finish it!
                action = new ISFBAction(a.toMap());
                ((ISFBAction*)action)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_server);
            }
            else if(a.toMap().value("ActionType").toInt() == 3)  /// ContentAction
            {
                /// Check ContentActionType
                if((ContentAction::ContentActionType)a.toMap().value("ContentActionType").toInt() == ContentAction::ShowScreenActionType)
                {
                    /// Add action to the temporary actions list/table thingy
                    action = new ShowScreenAction(a.toMap());
                    ((ContentAction*)action)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display);
                    /// Check if there is even a queue for this tag in the table
                    if(!m_tempTagActionTable.contains(targetID))
                    {
                        /// Tag wasn't in the table
                        m_tempTagActionTable.insert(targetID, QQueue<QQueue<Action*> >());
                        /// Create a new Queue and append it to the Tag's Queue
                        QQueue<Action*> temp;
                        temp.append(action);
                        m_tempTagActionTable[targetID].append(temp);
                    }
                    else
                    {
                        /// Check if this was a "solitary" ShowScreenAction, in which case we can just add a new Queue in the Tag's Queue
                        if(((ShowScreenAction*)action)->contentSerialNumber() == -1)
                        {
                            QQueue<Action*> temp;
                            temp.append(action);
                            m_tempTagActionTable[targetID].append(temp);
                        }
                        else
                        {
                            /// This ShowScreenAction has (a) related ContentUploadAction(s)

                            /// Check if there is already Queue with this content serial number
                            bool newContent = true;
                            foreach(QQueue<Action*> actionQueue, m_tempTagActionTable.value(targetID))
                            {
                                /// There shouldn't be any empty queues, but let's check anyway
                                if(!actionQueue.isEmpty())
                                {
                                    /// We check the Content serial number of the first Action in the Queue
                                    /// (which can be either a ShowScreenAction or an UploadContentAction hence the ContentActionType check)
                                    if(((ContentAction*)actionQueue.at(0))->contentActionType() == ContentAction::ShowScreenActionType)
                                    {
                                        if(((ShowScreenAction*)actionQueue.at(0))->contentSerialNumber() == ((ShowScreenAction*)action)->contentSerialNumber())
                                        {
                                            /// There was some sort of error, there shouldn't be two ShowScreenActions with the same content serial number (or what?)
                                            /// We ignore this situation at the moment
                                            newContent = false;
                                            break;
                                        }
                                    }
                                    else if(((ContentAction*)actionQueue.at(0))->contentActionType() == ContentAction::UploadContentActionType)
                                    {
                                        if(((UploadContentAction*)actionQueue.at(0))->contentSerialNumber() == ((UploadContentAction*)action)->contentSerialNumber())
                                        {
                                            /// The ShowScreenContent ALWAYS comes after the UploadContentActions (?) so we can just safely append it to the end of the Queue
                                            actionQueue.append(action);
                                            newContent = false;
                                            break;
                                        }
                                    }
                                }
                            }

                            if(newContent)
                            {
                                /// The Action was for new content
                                /// Create a new Queue and append it to the Tag's Queue
                                QQueue<Action*> temp;
                                temp.append(action);
                                m_tempTagActionTable[targetID].append(temp);
                            }
                        }
                    }
                }
                else if((ContentAction::ContentActionType)a.toMap().value("ContentActionType").toInt() == ContentAction::DeleteContentActionType)
                {

                }
                else if((ContentAction::ContentActionType)a.toMap().value("ContentActionType").toInt() == ContentAction::UploadContentActionType)
                {
                    action = new UploadContentAction(a.toMap());
                    ((ContentAction*)action)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display);
                    /// Add action to temporary actions list/table thingy
                    if(!m_tempTagActionTable.contains(targetID))
                    {
                        /// Tag wasn't in the table
                        m_tempTagActionTable.insert(targetID, QQueue<QQueue<Action*> >());
                        /// Create a new Queue and append it to the Tag's Queue
                        QQueue<Action*> temp;
                        temp.append(action);
                        m_tempTagActionTable[targetID].append(temp);
                    }
                    else
                    {
                        /// Check if there is already Queue with this content serial number
                        bool newContent = true;
                        foreach(QQueue<Action*> actionQueue, m_tempTagActionTable.value(targetID))
                        {
                            /// There shouldn't be any empty queues, but let's check anyway
                            if(!actionQueue.isEmpty())
                            {
                                /// We check the Content serial number of the first Action in the Queue
                                /// (which can be either a ShowScreenAction or an UploadContentAction hence the ContentActionType check)
                                if(((ContentAction*)actionQueue.at(0))->contentActionType() == ContentAction::ShowScreenActionType)
                                {
                                    if(((ShowScreenAction*)actionQueue.at(0))->contentSerialNumber() == ((ShowScreenAction*)action)->contentSerialNumber())
                                    {
                                        /// If the first Action was ShowScreenAction then we can safely just prepend the new action in front
                                        /// because the ShowScreenAction should always be the last action (which means it's the only Action in the Queue in this situation)
                                        actionQueue.prepend(action);
                                        newContent = false;
                                        break;
                                    }
                                }
                                else if(((ContentAction*)actionQueue.at(0))->contentActionType() == ContentAction::UploadContentActionType)
                                {
                                    if(((UploadContentAction*)actionQueue.at(0))->contentSerialNumber() == ((UploadContentAction*)action)->contentSerialNumber())
                                    {
                                        /// We found a Queue for this Action. Next we must find the right place in the Queue according to the packet serial number
                                        int i;
                                        for(i = 0; i < actionQueue.length(); i++)
                                        {
                                            /// Again we have to first check the ContentActionType, because fuck yeah bad design!
                                            if(((ContentAction*)actionQueue.at(i))->contentActionType() == ContentAction::UploadContentActionType)
                                            {
                                                if(((UploadContentAction*)actionQueue.at(i))->packetSerialNumber() > ((UploadContentAction*)action)->packetSerialNumber())
                                                {
                                                    actionQueue.insert(i, action);
                                                    /// Get out of the for-loop
                                                    break;
                                                }
                                            }
                                            else
                                            {
                                                /// The Action at "i" was a ShowScreenContent, add new Action in front of it
                                                actionQueue.insert(i, action);
                                                /// Get out of the for-loop
                                                break;
                                            }
                                        }
                                        /// Check if we found a place for the Action in the for-loop
                                        /// If not then append the Action to the list
                                        if(i == actionQueue.length())
                                        {
                                            actionQueue.append(action);
                                        }
                                        newContent = false;
                                        break;
                                    }
                                }
                            }
                        }

                        if(newContent)
                        {
                            /// The Action was for new content
                            /// Create a new Queue and append it to the Tag's Queue
                            QQueue<Action*> temp;
                            temp.append(action);
                            m_tempTagActionTable[targetID].append(temp);
                        }
                    }
                }
                else if((ContentAction::ContentActionType)a.toMap().value("ContentActionType").toInt() == ContentAction::GetContentActionType)
                {
                    /// @note GetContentAction is an AP action not a Tag action, something is wrong if you got in here!
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Unknown or unsupported ContentAction received";
                }
//                continue;
            }
            else
            {
                /// Unsupported Action for this type of Controller, ignore.
//                continue;
            }
        }
    }

    /// @todo Check if we can start a Tag's (or AP's) action handler

}

void ES_Core::messageHandler(const MPipeMessage &receivedMsg)
{
    /// Call base class handler first
    ControllerCore::messageHandler(receivedMsg);

    /// Check if this was an announcement of file message
    if(receivedMsg.DirectiveID() == ALP::DirID_Response && receivedMsg.DirectiveCMD() == ALP::DirCMD_AnnouncementOfFile)
    {
        /// Check if there is already a pending AP action
//        if(m_pendingAction != NULL)
//        {
//            /// @todo Something?
//            return;
//        }

        MPipe_AnnouncementOfFile *aof = (MPipe_AnnouncementOfFile*)&receivedMsg;
        /// Get tag id
        QString uid = QString::number(aof->getID(), 16);
        /// Get AoF data
        QByteArray aofData;
        quint8     fileID;
        quint8     offset;
        if(!aof->getPayloadData(fileID, offset, aofData))
        {
            /// Failed to extract AoF data from message (erroneous message?). Ignore message
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Erroneous Announcement of file message received from tag UID:" << uid << "Ignoring";
            return;
        }
        /// Get RSSI value from AoF message
        qint8 rssi = aof->getRSSI();

        /// Check if we have this tag in the tag list
        if(!m_tags.contains(uid))
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Announcement of file message received from an new tag. UID:" << uid;
            /// New tag found, inform backend
//            emit newTagFound(uid);

            /// Add new tag to list
            Tag* tag = new Tag(uid.toULongLong(NULL, 16), m_endpoint, m_comm);
            /// Connect deleteActionFromBackend signal
            QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SIGNAL(actionDone(QString)));
            m_tags.insert(uid, tag);
        }

        /// Check what file was sent in AoF
        if(fileID == 0x20)  /// Normal AoF (flags & voltage)
        {
            /// Send tag status data to backend
//            emit sendTagRSSIToBackend(uid, aof->getRSSI());
            /// Calculate voltage from received relative value
            float voltage = m_tags.value(uid)->getVoltageBase() * (quint8)aofData.data()[1];

//            float voltage = tag->getVoltageBase() * (float)aof->getVoltage();
//            emit sendTagVoltageToBackend(uid, voltage);
//            emit sendTagStatusToBackend(uid, rssi, voltage);

            /// Call tag's action handler
            m_tags.value(uid)->actionHandler();
        }
//        else if(fileID == 0xB3) /// Tag location message
//        {
//            /// Send RSSI data to backend
//            emit sendTagRSSIToBackend(uid, rssi);
//            /// Check if ATT Timer is running
//            /// @todo If it's not do we just ignore the message?
//            if(m_attTimer->isActive())
//            {
//                /// Check if there is enough data in the message to parse from
//                if(aofData.length() < 3) return;
//                /// Get the tag's current content serial number from the message data and update the Tag object's value
//                quint16 contentSerialNo = qFromBigEndian<quint16>((uchar*)aofData.data());
//                ((SC_Tag*)m_commHandler->m_tags.value(uid))->setContentSerialNo(contentSerialNo);

//                /// Get the tag's currently shown screen number from the message data
//                quint8 currentScreen = aofData.data()[2];

//                /// Extract the (possible) beacon data from the message
//    //            int beaconCount = (aofData.length() - 3) / 3;
//                for(int i = 3; i+2 < aofData.length(); i+=3)
//                {
//                    quint16 vid = qFromBigEndian<quint16>((uchar*)(aofData.data() + i));
//                    quint8 rssi = aofData.data()[i+2];
//                }
//            }
//        }
    }
    /// Check if this was a TX Done message
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_TXDone)
    {
//        /// @todo Decide the TXDone sent message value with Antti
////        if(((MPipe_Agaidi_TXDone*)(&receivedMsg))->sentMessage == 0xA0)     /// Sync message
//        {
//            /// Check if ATT timer is already running (shouldn't be)
//            if(!m_attTimer->isActive())
//            {
//                m_attTimer->start();
//            }
//            else
//            {
//                /// @todo Timer already running, what should we do?
//            }
//        }
////        else if() /// Show content
//        {

//        }
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Message received from DASH7Client interface. DirID:" << QString::number(receivedMsg.DirectiveID(), 16)
                 << " DirCMD:" << QString::number(receivedMsg.DirectiveCMD(), 16);
    }
}

void ES_Core::actionHandler(Action *action)
{

}

bool ES_Core::tempActionTableContainsAction(const QString &actionID, const QString &targetID)
{
    /// We must check the m_tempTagActionTable as well
    if(m_tempTagActionTable.contains(targetID))
    {
        foreach (QQueue<Action*> tagActionQueue, m_tempTagActionTable.value(targetID))
        {
            foreach (Action *action, tagActionQueue)
            {
                if(action->actionID() == actionID)
                {
                    return true;
                }
            }
        }
    }
    return false;
}
