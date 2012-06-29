#include "controllercore.h"

ControllerCore::ControllerCore(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                                                       DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, quint64 apID, QObject *parent) :
    QObject(parent)
{
    m_comm              = comm;
    m_endpoint          = endpoint;
    m_client            = client;
    m_server            = server;
    m_display           = disp;
    m_backend           = backend;

    m_pendingAction     = NULL;
    m_defaultTagParams  = NULL;
    m_apID              = apID;

    m_backendTimer      = new QTimer(this);
    QObject::connect(m_backendTimer, SIGNAL(timeout()), this, SLOT(queryBackend()));
    m_backendTimer->setInterval(BACKEND_QUERY_TIMEOUT);
    m_backendTimer->start();
}

void ControllerCore::backendResponseHandler(bool ok, quint32 requestID, QVariant responseData)
{
    if(!m_backendRequests.isEmpty())
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: ";
        /// Find the corresponding RESTRequest struct from the list
        BackendRESTConnection::RESTRequest *request = NULL;
        int i;
        for (i = 0; i < m_backendRequests.length(); i++)
        {
            if(m_backendRequests.at(i)->requestID == requestID)
            {
                /// Request found, jump out of the for loop
                request = m_backendRequests.takeAt(i);
                break;
            }
        }
        if(request == NULL)
        {
            /// :(
        }

        /// Check if the request was successful
        if(ok)
        {
            /// Check the request type and handle the response accordingly
            switch(request->requestType)
            {
                case BackendRESTConnection::GetAPActionIDList:
                {
                    /// Parse json
                    /// @note Should this parsing be done in the newActionIDs method?
                    QMap<QString, QString> actionIDList;

                    QVariantList actions = responseData.toMap().value("Actions").toList();

                    foreach(QVariant action, actions)
                    {
                        actionIDList.insertMulti(action.toMap().value("TargetDeviceID").toString(), action.toMap().value("ActionID").toString());
                    }
                    this->newActionIDs(actionIDList);
                }
                break;

                case BackendRESTConnection::GetAction:
//                    this->newAction(responseData);
//                break;

                case BackendRESTConnection::GetActions:
                    this->newActions(responseData);
                break;

                case BackendRESTConnection::DeleteAPAction:
                    this->actionDeletedFromBackend(request->parameters.at(1).toString());
                break;

                case BackendRESTConnection::PutTag:
                    /// Do nothing
                break;

                case BackendRESTConnection::PutNewTag:
                    /// Do nothing
                break;

                default:
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Unsupported or unknown request type found in m_backendRequests list";
                break;
            }
        }
        else
        {
            /// @todo Request failed, retry
            /// @note The ok-variable should probably be checked inside the above switch-case, because the error handling is different for different requests as well
        }

        /// Delete the handled request
        if(request != NULL) delete request;
    }
}

void ControllerCore::newActionIDs(QMap<QString, QString> actionIDs)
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

                /// Since this Tag is new we can safely get all the actions from the backend for it, without checking if they already exist in the tag's Action list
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
                    if(!m_tags.value(targetID/*.toULongLong(NULL, 16)*/)->hasAction(id))
//                    if(!actionRequested(id, targetID))
                    {
//                        emit getAction(id);
                        m_backendRequests.append(m_backend->getAction(m_apID, id));
                    }
                }
            }
        }
    }
}

//void ControllerCore::newActions(QList<Action *> newActions)
//{


//    for(int i = 0; i < newActions.count(); i++)
//    {
//        /// @todo Check action type. AP Actions are stored in their own queue!
//        bool ok = false;
//        quint64 uid = newActions.at(i)->targetID().toULongLong(&ok, 16);
//        if(!ok) continue;   /// Conversion to quint64 failed (probably an AP Action), start next loop iteration

//        /// Check if target is this AP
//        /// @todo Find out if AP id's are the same format as tag UID's
//        if(uid == m_apID)
//        {
//            foreach (Action *a, m_apActions)
//            {
//                if(*a == *newActions.at(i))
//                {
//                    /// Action was already in the list, start next loop iteration
//                    continue;
//                }
//            }
//            /// Set interface objects
////            newActions.at(i)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_server, m_disp);
//            /// Action was not in the list
//            m_apActions.append(newActions.takeAt(i));
//        }
//        else
//        {
//            if(!m_tags.contains(uid))
//            {
//                /// New tag, add it to the tag list
//                Tag* tag = new Tag(uid, m_endpoint, m_comm);
//    //            tag->moveToThread(QThread::currentThread());
//                /// Connect deleteActionFromBackend signal
//                QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SIGNAL(actionDone(QString)));
//                m_tags.insert(uid, tag);
//            }
//            /// Add the new Action to the tag's Action list
//            /// Return value specifies if it was added successfully
//            if(m_tags.value(uid)->addNewAction(newActions.at(i)))
//            {
//                /// Set interface objects
////                newActions.at(i)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_server, m_disp);
//                // /// Move Action object to this thread
//                // /// @todo Should the Action objects be constructed here and not in the BackendRESTCommunication class when they are received from the backend. Then we wouldn't have to do this thread switching thing here.
//    //            newActions.at(i)->moveToThread(QThread::currentThread());
//                /// Action is removed from the new Actions list because all of its contents (i.e. duplicate Actions) are deleted at the end of this method
//                newActions.takeAt(i);
//            }
//        }
//    }

//    /// Delete all duplicate actions
//    qDeleteAll(newActions);
//    /// Delete the QList itself
////    delete newActions;
//}




void ControllerCore::messageHandler(const MPipeMessage &receivedMsg)
{
    if(receivedMsg.DirectiveID() == ALP::DirID_Logger)
    {
        /// @todo Check logger message type
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Received a logger message: " << receivedMsg.payload();
        /// @todo Send logger message to backend
    }
}

////    m_cLogic.messageHandler(receivedMsg);

//    /// Check if this was an announcement of file message
//    if(receivedMsg.DirectiveID() == ALP::DirID_Response && receivedMsg.DirectiveCMD() == ALP::DirCMD_AnnouncementOfFile)
//    {
//        /// Check if there is already a pending AP action
//        if(m_pendingAction != NULL)
//        {
//            /// @todo Something?
//            return;
//        }

//        MPipe_AnnouncementOfFile *aof = (MPipe_AnnouncementOfFile*)&receivedMsg;
//        /// Get tag id
//        quint64 uid = aof->getID();
//        /// Get AoF data
//        QByteArray aofData;
//        quint8     fileID;
//        quint8     offset;
//        if(!aof->getPayloadData(fileID, offset, aofData))
//        {
//            /// Failed to extract AoF data from message (erroneous message?). Ignore message
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Erroneous Announcement of file message received from tag UID:" << uid << "Ignoring";
//            return;
//        }

//        /// Check if we have this tag in the tag list
//        if(!m_tags.contains(uid))
//        {
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Announcement of file message received from an new tag. UID:" << uid;
//            /// New tag found, inform backend
////            emit newTagFound(uid);

//            /// Add new tag to list
//            Tag* tag = new Tag(uid, m_endpoint, m_comm);
//            /// Connect deleteActionFromBackend signal
//            QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SIGNAL(actionDone(QString)));
//            m_tags.insert(uid, tag);
//        }

//        /// Check what file was sent in AoF
//        if(fileID == 0x20)  /// Normal AoF (flags & voltage)
//        {
//            /// Send tag status data to backend
////            emit sendTagRSSIToBackend(uid, aof->getRSSI());
//            /// Calculate voltage from received relative value
//            float voltage = m_tags.value(uid)->getVoltageBase() * (float)aofData.data()[1];
////            float voltage = tag->getVoltageBase() * (float)aof->getVoltage();
////            emit sendTagVoltageToBackend(uid, voltage);
////            emit sendTagStatusToBackend(uid, aof->getRSSI(), voltage);

//            /// Call tag's action handler
//            m_tags.value(uid)->actionHandler();
//        }
//        else if(fileID == 0xB3) /// Tag location message
//        {
//            /// Check if there is enough data in the message to parse from
//            if(aofData.length() < 3) return;
//            /// Get the tag's current content serial number from the message data and update the Tag object's value
//            quint16 contentSerialNo = qFromBigEndian<quint16>((uchar*)aofData.data());
//            ((SC_Tag*)m_tags.value(uid))->setContentSerialNo(contentSerialNo);

//            /// Get the tag's currently shown screen number from the message data
//            quint8 currentScreen = aofData.data()[2];

//            /// Extract the (possible) beacon data from the message
////            int beaconCount = (aofData.length() - 3) / 3;
//            for(int i = 3; i+2 < aofData.length(); i+=3)
//            {
//                quint16 vid = qFromBigEndian<quint16>((uchar*)(aofData.data() + i));
//                quint8 rssi = aofData.data()[i+2];
//            }
//        }
//    }
//    /// Check if this was a TX Done message
//    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_TXDone)
//    {
////        if(((MPipe_Agaidi_TXDone*)(&receivedMsg))->sentMessage == 0xA0)     /// Sync message
//        {

//        }
//    }
//    else
//    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Message received from DASH7Client interface. DirID:" << receivedMsg.DirectiveID() << " DirCMD:" << receivedMsg.DirectiveCMD();
//    }
//}


void ControllerCore::actionDeletedFromBackend(const QString &actionID)
{
    /// @todo Having the target ID here would help a lot!
    /// First search all tags for the action
    foreach (Tag *tag, m_tags)
    {
        /// Returns true if this action was in the tag's action queue and it was successfully deleted
        if(tag->removeDoneAction(actionID))
        {
            /// Action IDs are unique(?), no need to continue searching
            return;
        }
    }
    /// This apparently was not a Tag action, search AP Actions
    this->removeDoneAPAction(actionID);
}

void ControllerCore::updateDefaultTagParameters(QHash<QString, QHash<int, QByteArray> > *defaultTagParams)
{
    if(m_defaultTagParams != NULL)
    {
        delete m_defaultTagParams;
        m_defaultTagParams = defaultTagParams;
    }
}

void ControllerCore::apActionDone(const QString &actionID, bool local)
{
    /// Local Actions should be deleted immediately
    if(local)
    {
        this->removeDoneAPAction(actionID);
    }
    else
    {
        m_backendRequests.append(m_backend->deleteAction(m_apID, actionID));
//        emit actionDone(actionID);
    }
    this->actionHandler();
}

void ControllerCore::actionHandler()
{
    foreach (Action *a, m_apActions)
    {
        /// Get the next undone action
        if(!a->isDone())
        {
            /// Run the action
            a->run();
            return;
        }
    }
}

bool ControllerCore::removeDoneAPAction(const QString &actionID)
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

void ControllerCore::queryBackend()
{
//    m_backend->getAction(m_apID, "57bfbd0c-b433-43e9-8767-4721ba1d1ce2");
//    m_backend->getActions(m_apID, "0");
    m_backend->getAPActionIDList(m_apID);
    return;

    /// Check if there already is a pending GetActions request, if there is don't make a new one
    foreach(BackendRESTConnection::RESTRequest *request, m_backendRequests)
    {
        if(request->requestType == BackendRESTConnection::GetActions) return;
    }

    m_backendRequests.append(m_backend->getActions(m_apID, QString::number(m_latestActionID, 16)));
}
