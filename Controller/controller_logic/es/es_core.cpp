#include "es_core.h"

ES_Core::ES_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                   BackendRESTConnection *backend, QString apID, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, apID, parent)
{
    m_IDOfCurrentTarget = "";
    m_tagTimeoutValue = 200000;

//    /// @test Testing the m_statusTimer
//    Tag *tag = new ES_Tag("1DAAAA1DBBBBBBB6", m_endpoint, m_comm, m_client, m_server, m_display);
//    /// Connect deleteActionFromBackend signal
//    QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SLOT(actionDone(QString)));
//    /// Connect releaseCore signal
//    QObject::connect(tag, SIGNAL(releaseCore(QString)), this, SLOT(clearCurrentTarget(QString)));
//    /// Connect Tag status signal(s)
//    QObject::connect(tag, SIGNAL(updateTagStatus(QString,qint8,float)), this, SLOT(updateTagStatus(QString,qint8,float)));
//    /// Connect RSSI upload signal
//    QObject::connect(tag, SIGNAL(updateTagRSSI(QString,qint8)), this, SLOT(updateRSSI(QString,qint8)));

//    QTimer *tagTimer = new QTimer();
//    tagTimer->setSingleShot(true);
//    tagTimer->setInterval(m_tagTimeoutValue);
//    QObject::connect(tagTimer, SIGNAL(timeout()), this, SLOT(tagCommunicationTimeout()));
//    m_timerTable.insert(tagTimer, "1DAAAA1DBBBBBBB6");
//    m_tags.insert("1DAAAA1DBBBBBBB6", tag);
//    tagTimer->start();


//    /// @test Testing the m_statusTimer
//    Tag *tag = new ES_Tag("1DAAAA1DBBBBBBB9", m_endpoint, m_comm, m_client, m_server, m_display);
//    /// Connect deleteActionFromBackend signal
//    QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SLOT(actionDone(QString)));
//    /// Connect releaseCore signal
//    QObject::connect(tag, SIGNAL(releaseCore(QString)), this, SLOT(clearCurrentTarget(QString)));
//    /// Connect Tag status signal(s)
//    QObject::connect(tag, SIGNAL(updateTagStatus(QString,qint8,float)), this, SLOT(updateTagStatus(QString,qint8,float)));
//    /// Connect RSSI upload signal
//    QObject::connect(tag, SIGNAL(updateTagRSSI(QString,qint8)), this, SLOT(updateRSSI(QString,qint8)));

//    QTimer *tagTimer = new QTimer();
//    tagTimer->setSingleShot(true);
//    tagTimer->setInterval(m_tagTimeoutValue);
//    QObject::connect(tagTimer, SIGNAL(timeout()), this, SLOT(tagCommunicationTimeout()));
//    m_timerTable.insert(tagTimer, "1DAAAA1DBBBBBBB9");
//    m_tags.insert("1DAAAA1DBBBBBBB9", tag);
    //    tagTimer->start();
}

ES_Core::ES_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                 BackendRESTConnection *backend, const QVariantMap &data, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, data.value("ES_Core").toMap(), parent)
{
    m_IDOfCurrentTarget = "";
    m_tagTimeoutValue = 200000;

    /// @todo Parse data
}


void ES_Core::newActions(const QVariant &actionsJSON)
{
    foreach(QVariant a, actionsJSON.toList())
    {
        /** @todo There is something funky in the JSON.
          * There is an "extra level" in the array that we receive so we have to jump through hoops a bit here to get the actual QVariant that we want
          * Figure out with Shahin how to fix this in the backend if possible */
        a = a.toMap().begin().value();
//        qDebug() << a;

        QString targetID = a.toMap().value("TargetDeviceID").toString().toUpper();

        /// Check if target is this AP
        /// @todo Find out if AP id's are the same format as tag UID's
        if(targetID == m_apID)
        {
            bool newAction = true;
            foreach (Action *apAction, m_apActions)
            {
                /// Check if we already have this action in the list (we shouldn't have!)
                if(a.toMap().value("ActionSerialNumber").toString() == apAction->actionID())
                {
                    /// Action was already in the list, stop searching
                    newAction = false;
                    break;
                }
            }

            /// We already have this Action in the queue, go to next Action in the actionsJSON
            if(!newAction) continue;

            /// Check if this is a proper accepted action for this type of AP and if it is then construct it
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Warning! AP Action handling is not yet implemented in ES_Core";

            /// Update m_latestActionID
            /// @todo HANDLE INT OVERFLOW!
//            if(action->actionID().toULongLong() >= m_latestActionID + 1)
//            {
//                m_latestActionID = (quint64)action->actionID().toULongLong();
//            }
            if(a.toMap().value("ActionSerialNumber").toString().toULongLong(/*0,16*/) >= m_latestActionID + 1)
            {
                m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
            }
        }
        else
        {
            Action *action;
            /// Check if this is a proper accepted action for this type of Tags and if it is then construct it
//            if(a.toMap().value("ActionType").toInt() == 0)  /// ImageChangeAction
//            {
//                action = new ImageChangeAction(a.toMap());
//                ((ImageChangeAction*)action)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display);
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "New image change action";
//            }
//            else if(a.toMap().value("ActionType").toInt() == 2)  /// IFSBAction (Read/Write)
            /*else*/ if(a.toMap().value("ActionType").toInt() == 1)  /// IFSBAction (Read/Write)
            {
                /// @todo ISFBAction class is not finished. Finish it!
                action = new ISFBAction(a.toMap());
                ((ISFBAction*)action)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display, m_server);
            }
//            else if(a.toMap().value("ActionType").toInt() == 3)  /// ContentAction
            else if(a.toMap().value("ActionType").toInt() == 2)  /// ContentAction
            {
                /// Check ContentActionType
                if((ContentAction::ContentActionType)a.toMap().value("ContentActionType").toInt() == ContentAction::ShowScreenActionType)
                {
                    action = new ShowScreenAction(a.toMap());
                    ((ContentAction*)action)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display, m_server);
                }
                else if((ContentAction::ContentActionType)a.toMap().value("ContentActionType").toInt() == ContentAction::DeleteContentActionType)
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! DeleteContentActions not supported yet!";
                    continue;
                }
                else if((ContentAction::ContentActionType)a.toMap().value("ContentActionType").toInt() == ContentAction::UploadContentActionType
                     || (ContentAction::ContentActionType)a.toMap().value("ContentActionType").toInt() == ContentAction::UploadAndShowContentActionType)
                {
                    action = new UploadContentAction(a.toMap());
                    ((ContentAction*)action)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display, m_server);
                }
//                else if((ContentAction::ContentActionType)a.toMap().value("ContentActionType").toInt() == ContentAction::GetContentActionType)
//                {
//                    /// @note GetContentAction is an AP action not a Tag action, something is wrong if you got in here!
//                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Unknown or unsupported ContentAction received";
                    continue;
                }
            }
            else
            {
                /// Unsupported Action for this type of Controller, ignore.
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Unknown or unsupported Action received";
                continue;
            }

            /// Set synctrain variable
            action->setSyncTrain(true);

            if(!m_tags.contains(targetID))
            {
                /// New tag, add it to the tag list
                Tag* tag = new ES_Tag(targetID, m_endpoint, m_comm, m_client, m_server, m_display);
    //            tag->moveToThread(QThread::currentThread());
                /// Connect deleteActionFromBackend signal
                QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SLOT(actionDone(QString)));
                /// Connect releaseCore signal
                QObject::connect(tag, SIGNAL(releaseCore(QString)), this, SLOT(clearCurrentTarget(QString)));
                /// Connect Tag status signal(s)
                QObject::connect(tag, SIGNAL(updateTagStatus(QString,qint8,float)), this, SLOT(updateTagStatus(QString,qint8,float)));
                /// Connect RSSI upload signal
                QObject::connect(tag, SIGNAL(updateTagRSSI(QString,qint8)), this, SLOT(updateRSSI(QString,qint8)));
                /// Connect logging signal
                QObject::connect(tag, SIGNAL(tagEvent(QString,Client::EventType,QString,QString)), this, SLOT(logTagEvent(QString,Client::EventType,QString,QString)));

                QTimer *tagTimer = new QTimer();
                tagTimer->setSingleShot(true);
                tagTimer->setInterval(m_tagTimeoutValue);
                QObject::connect(tagTimer, SIGNAL(timeout()), this, SLOT(tagCommunicationTimeout()));
                /// @todo store Tag pointer as m_timerTable values instead of Tag IDs?
                m_timerTable.insert(tagTimer, targetID);
                m_tags.insert(targetID, tag);
                m_tagList.append(tag);
                tagTimer->start();
            }


            /// Add the new Action to the tag's Action list
            /// Return value specifies if it was added successfully
            if(m_tags.value(targetID)->addNewAction(action))
            {
                /// Update m_latestActionID
                /// @todo HANDLE INT OVERFLOW!
                if(action->actionID().toULongLong() >= m_latestActionID + 1)
                {
                    m_latestActionID = (quint64)action->actionID().toULongLong();
                }
//                else
//                {
//                    qDebug() << "TEST";
//                }

                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Action added to tag's list";
                /// Set interface objects
//                newActions.at(i)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_server, m_disp);
                // /// Move Action object to this thread
                // /// @todo Should the Action objects be constructed here and not in the BackendRESTCommunication class when they are received from the backend. Then we wouldn't have to do this thread switching thing here.
    //            newActions.at(i)->moveToThread(QThread::currentThread());
                /// Action is removed from the new Actions list because all of its contents (i.e. duplicate Actions) are deleted at the end of this method
//                newActions.takeAt(i);
            }
            else
            {
                delete action;
            }
        }
    }

    /// @todo Check if we can start a Tag's (or AP's) action handler
    this->startHandler();
}

void ES_Core::newTags(const QVariant &tagsJSON)
{
    foreach (QVariant v, tagsJSON.toList())
    {
        QString tagID = v.toString().toUpper();
        if(!m_tags.contains(tagID))
        {
            /// New tag, add it to the tag list
            Tag* tag = new ES_Tag(tagID, m_endpoint, m_comm, m_client, m_server, m_display);
            /// Connect deleteActionFromBackend signal
            QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SLOT(actionDone(QString)));
            /// Connect releaseCore signal
            QObject::connect(tag, SIGNAL(releaseCore(QString)), this, SLOT(clearCurrentTarget(QString)));
            /// Connect Tag status signal(s)
            QObject::connect(tag, SIGNAL(updateTagStatus(QString,qint8,float)), this, SLOT(updateTagStatus(QString,qint8,float)));
            /// Connect RSSI upload signal
            QObject::connect(tag, SIGNAL(updateTagRSSI(QString,qint8)), this, SLOT(updateRSSI(QString,qint8)));
            /// Connect logging signal
            QObject::connect(tag, SIGNAL(tagEvent(QString,Client::EventType,QString,QString)), this, SLOT(logTagEvent(QString,Client::EventType,QString,QString)));
            QTimer *tagTimer = new QTimer();
            tagTimer->setSingleShot(true);
            tagTimer->setInterval(m_tagTimeoutValue);
            QObject::connect(tagTimer, SIGNAL(timeout()), this, SLOT(tagCommunicationTimeout()));
            /// @todo Use Tag pointers as m_timerTable values instead of Tag IDs?
            m_timerTable.insert(tagTimer, tagID);
            m_tags.insert(tagID, tag);
            m_tagList.append(tag);
            tagTimer->start();
        }
    }
}

void ES_Core::messageHandler(const MPipeMessage &receivedMsg)
{
    /// Call base class handler first
    ControllerCore::messageHandler(receivedMsg);

    /// Check if this was an announcement of file message
    if(receivedMsg.DirectiveID() == ALP::DirID_Response && receivedMsg.DirectiveCMD() == ALP::DirCMD_AnnouncementOfFile)
    {
        MPipe_AnnouncementOfFile *aof = (MPipe_AnnouncementOfFile*)&receivedMsg;

        /// Get tag id
        QString uid = aof->getSenderID();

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
        if(m_tags.contains(uid))
        {
            /// Check what file was sent in AoF
            if(fileID == 0x20)  /// Normal AoF (flags & voltage)
            {
                /// Reset tag timer
                foreach(QTimer *t, m_timerTable.keys())
                {
                    if(m_timerTable.value(t) == uid)
                    {
                        t->start();
                    }
                }

                /// Send tag status data to backend
    //            emit sendTagRSSIToBackend(uid, aof->getRSSI());
                /// Calculate voltage from received relative value
                float voltage = m_tags.value(uid)->getVoltageBase() * (quint8)aofData.data()[1];

    //            float voltage = tag->getVoltageBase() * (float)aof->getVoltage();
    //            emit sendTagVoltageToBackend(uid, voltage);
//                emit sendTagStatusToBackend(uid, rssi, voltage);
                /// @todo Store request
//                m_backend->putTag(uid, rssi, voltage);

                if(m_backendRequests.count() < m_maxBackendRequests)
                {
                    RESTRequest *request = new RESTRequest();
                    m_backend->putTag(uid, rssi, voltage, request);
                    QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                    request->timer.start();
                    m_backendRequests.append(request);
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
                }
            }
//            /// forward message to the (ES_)Tag object
//            ((ES_Tag*)m_tags.value(uid))->announcementOfFile(aof);
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Announcement of file message received from unknown tag UID:" << uid << "Ignoring";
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

//void ES_Core::actionHandler(/*Action *action*/)
//{
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "AP Action handler not implemented yet!";
//}

void ES_Core::startHandler()
{
    /// Check if there is a running action handler
    if(m_IDOfCurrentTarget.isEmpty())
    {
        /// First we check if there are any AP Actions, they have priority over Tag actions(?)
        if(m_apActions.isEmpty())
        {
            /// No AP Actions. Check if there is any Tag actions
            QLinkedListIterator<Tag*> t(m_tagList);

            while(t.hasNext())
            {
                Tag *tag = t.next();
                if(tag->hasUndoneActions())
                {
                    /// Set m_IDOfCurrentTarget variable
                    m_IDOfCurrentTarget = tag->ID();
                    /// Start action handler
                    /// @todo Can we start the handler here or do we have to do it later?
                    tag->actionHandler();
                    /// Get out of the foreach-loop
                    break;
                }
            }


//            /// @todo Should most likely devise a fancier algorithm to determine which actionHandler should be started.
//            /// Current way gives precedence to the tags that are first in the table
//            /// (Though the items in a QHash are arbitarily ordered they (probably?!) don't change order between each check unless the hash table is modified. (SHOULD TEST THIS!))
//            foreach(Tag *t, m_tags)
//            {
//                if(t->hasUndoneActions())
//                {
//                    /// Set m_IDOfCurrentTarget variable
//                    m_IDOfCurrentTarget = t->ID();
//                    /// Start action handler
//                    /// @todo Can we start the handler here or do we have to do it later?
//                    t->actionHandler();
//                    /// Get out of the foreach-loop
//                    break;
//                }
//            }
        }
        else
        {
            /// There were AP actions. Now we check if there are any UNDONE AP actions
            foreach (Action *a, m_apActions)
            {
                if(!a->isDone())
                {
                    /// Set m_IDOfCurrentTarget variable
                    m_IDOfCurrentTarget = m_apID;
                    /// Start action handler
                    this->actionHandler();
                    /// Get out of the foreach-loop
                    break;
                }
            }
        }
    }
}

void ES_Core::actionDone(const QString &actionID)
{
    /// @todo We MUST forward the target ID to this function for checking in the future!
//    m_IDOfCurrentTarget.clear();
    ControllerCore::actionDone(actionID);
}

void ES_Core::clearCurrentTarget(const QString &targetID)
{
    if(m_IDOfCurrentTarget == targetID)
    {
        m_IDOfCurrentTarget.clear();
    }
    /// Move Tag to the back of the m_tagList if there is more than one tag (should it be more than one?)
    if(m_tagList.count() > 1)
    {
        if(m_tagList.removeOne(m_tags.value(targetID)))
        {
            m_tagList.append(m_tags.value(targetID));
        }
    }

    /// Call startHandler()
    this->startHandler();
}

void ES_Core::tagCommunicationTimeout()
{
//    /// @test disabled
//    return;

    /// Get the QTimer pointer that sent the timeout signal
    QTimer *timer = qobject_cast<QTimer *>(sender());
    /// Get the corresponding Tag ID
    QString tagID = m_timerTable.value(timer);

    /// Create new ISFBAction action
    QMap<quint8, QByteArray> temp;
    temp.insert(0x20, QByteArray());
    ISFBAction *action = new ISFBAction("-1", tagID, temp, 0);

//    /// Connect actionDone signal
//    QObject::connect(action, SIGNAL(actionDone(QString, bool)), this, SLOT(actionDone(QString, bool)));
//    /// Connect uploadRSSI signal
//    QObject::connect(action, SIGNAL(uploadRSSI(qint8)), this, SLOT(newRawTagStatus(qint8)));
//    /// Connect uploadRawStatus signal
//    QObject::connect(action, SIGNAL(uploadRawStatus(qint8,qint16)), this, SLOT(newRawTagStatus(qint8,qint16)));
    action->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display, m_server);
    action->setRemote(true);
    action->setSyncTrain(true);
    action->setActionDetails("Voltage query Action");
//    m_actionQueue.insertMulti(0, action);
    /// @todo fix
    if(!m_tags.value(tagID)->hasUndoneActions())
    {
        if(m_tags.value(tagID)->addNewPriorityAction(action))
        {
            this->logTagEvent(tagID, Client::NormalEvent, "No voltage data received from Tag in the set timeframe. Starting a query.", "");
        //    this->actionHandler();
            /// @todo We might need to move the Tag in front of the m_tagList
            this->startHandler();
            /// @note Do we want to restart the timer?
            timer->start();
        }
        else
        {
            /// Action already in queue
            delete action;
            /// @note Do we want to restart the timer?
            timer->start();
        }
    }
    else
    {
        /// Actions already in queue
        delete action;
        /// @note Do we want to restart the timer?
        timer->start();
    }
}

void ES_Core::saveControllerData() const
{
    /// @todo ALL
}
