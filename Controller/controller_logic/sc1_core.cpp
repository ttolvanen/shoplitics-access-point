#include "sc1_core.h"

SC1_Core::SC1_Core(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                   BackendRESTConnection *backend, quint64 apID, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, apID, parent)
{
    m_att = 300;
//    m_attTimer = new QTimer(this);
//    m_attTimer->setSingleShot(true);
//    m_attTimer->setInterval(m_att);
}


void SC1_Core::newAction(const QVariant &actionJSON)
{
    foreach(QVariant a, actionJSON.toMap())
    {
//        qDebug() << a;
        Action *action;
        QString targetID = a.toMap().value("TargetDeviceID").toString();
//        if(!ok) continue;   /// Conversion to quint64 failed (probably an AP Action), start next loop iteration

        /// Check if target is this AP
        /// @todo Find out if AP id's are the same format as tag UID's
        if(targetID.toULongLong(NULL, 16) == m_apID)
        {
            foreach (Action *apAction, m_apActions)
            {
                /// Check if we already have this action in the list
                if(a.toMap().value("ActionID").toString() == apAction->actionID())
                {
                    /// Action was already in the list, start next loop iteration
                    continue;
                }
            }

            /// Check if this is a proper an accepted action for this type of AP and if it is then construct it
            if(a.toMap().value("ActionType").toInt() == 3 && a.toMap().value("ContentActionType") == 3)  /// GetContentAction
            {
                action = new GetContentAction(a.toMap());
                /// Set interface objects
                ((GetContentAction*)action)->setInterfaceObjects(m_backend);
                /// Set current serial number
                ((GetContentAction*)action)->setCurrentSerialNum(m_contentList.currentSerialNumber());
                /// Connect signals
                QObject::connect(action, SIGNAL(newContent(QVariant)), this, SLOT(newContent(QVariant)));
//                QObject::connect(action, SIGNAL(newRules(QVariant)), this, SLOT(newRules(QVariant)));
                QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(apActionDone(QString,bool)));
                m_apActions.append(action);

                /// Run action handler
                this->actionHandler();
            }
            else
            {
                /// ERROR
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown or unsupported Content Action received from backend. Ignoring";
            }
        }
        else
        {
            /// No tag specific actions for this Controller type!
        }
    }
}


void SC1_Core::newActions(const QVariant &actionsJSON)
{

//    QVariantList isfbWriteActions   = actionsJSON.toMap()["ISFBWriteAction"].toList();
//    QVariantList imageChangeActions = actionsJSON.toMap()["ImageChangeAction"].toList();

    QVariantList actions = actionsJSON.toMap().value("ISFBWriteAction").toList();
    actions.append(actionsJSON.toMap().value("ImageChangeAction").toList());
    actions.append(actionsJSON.toMap().value("APAction").toList());
    actions.append(actionsJSON.toMap().value("ContentAction").toList());

    /// @todo Figure out which Controller types should accept which Actions

    foreach(QVariant a, actions)
    {
        Action *action;
//        switch(a.toMap().value("ActionType").toInt())
//        {
//            case 0: /// ImageChangeAction
//            action = new ImageChangeAction(a.toMap());
//            break;

//            case 2: /// AP Actions
//            /// Not implemented yet
//            break;

//            case 3: /// ISFBWriteAction
//            /// @todo Check if it's a read or write action!
//            action = new ISFBWriteAction(a.toMap());
//            break;

//            case 4: /// ContentActions
//            switch(a.toMap().value("ContentType").toInt())
//            {
//                /// Show screen
//                case 0:
//                action = new ScreenShowAction(a.toMap());
//                break;

//                /// Delete content
//                case 1:
//                action = new ContentDeleteAction(a.toMap());
//                break;

//                /// Upload content
//                case 1:
//                action = new ContentUploadAction(a.toMap());
//                break;

//                /// Get content
//                case 2:
//                action = new GetContentAction(a.toMap());
//                /// Connect signals
//                QObject::connect(action, SIGNAL(newContent(QVariant)), this, SLOT(newContent(QVariant)));
//                QObject::connect(action, SIGNAL(newRules(QVariant)), this, SLOT(newRules(QVariant)));
//                break;

//                default: /// Unknown or unsupported content Action, ignore it
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown or unsupported Content Action received from backend. Ignoring";
//                continue;
//            }
//            break;

//            default: /// Unknown or unsupported Action, ignore it
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown or unsupported Action received from backend. Ignoring";
//            continue;
//        }

//        bool ok = false;
        QString targetID = a.toMap().value("TargetID").toString();
//        if(!ok) continue;   /// Conversion to quint64 failed (probably an AP Action), start next loop iteration

        /// Check if target is this AP
        /// @todo Find out if AP id's are the same format as tag UID's
        if(targetID.toULongLong(NULL, 16) == m_apID)
        {
            foreach (Action *apAction, m_apActions)
            {
                /// Check if we already have this action in the list
                if(a.toMap().value("ActionID").toString() == apAction->actionID())
                {
                    /// Action was already in the list, start next loop iteration
                    continue;
                }
            }

            /// Check if this is a proper an accepted action for this type of AP and if it is then construct it
            if(a.toMap().value("ActionType").toInt() == 4 && a.toMap().value("ContentType") == 3)  /// GetContentAction
            {
                action = new GetContentAction(a.toMap());
                /// Set interface objects
                ((GetContentAction*)action)->setInterfaceObjects(m_backend);
                /// Connect signals
                QObject::connect(action, SIGNAL(newContent(QVariant)), this, SLOT(newContent(QVariant)));
                QObject::connect(action, SIGNAL(newRules(QVariant)), this, SLOT(newRules(QVariant)));
                m_apActions.append(action);
            }
            else
            {
                /// ERROR
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown or unsupported Action received from backend. Ignoring";
            }
        }
        else
        {
            /// No tag specific actions for this Controller type!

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
//            if(m_tags.value(uid)->addNewAction(action))
//            {
//                /// Set interface objects
////                newActions.at(i)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_server, m_disp);
//                // /// Move Action object to this thread
//                // /// @todo Should the Action objects be constructed here and not in the BackendRESTCommunication class when they are received from the backend. Then we wouldn't have to do this thread switching thing here.
//    //            newActions.at(i)->moveToThread(QThread::currentThread());
//                /// Action is removed from the new Actions list because all of its contents (i.e. duplicate Actions) are deleted at the end of this method
//                newActions.takeAt(i);
//            }
//            else
//            {
//                delete action;
//            }
        }

    }
}

void SC1_Core::messageHandler(const MPipeMessage &receivedMsg)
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
            float voltage = m_tags.value(uid)->getVoltageBase() * (float)aofData.data()[1];
//            float voltage = tag->getVoltageBase() * (float)aof->getVoltage();
//            emit sendTagVoltageToBackend(uid, voltage);
//            emit sendTagStatusToBackend(uid, aof->getRSSI(), voltage);

            /// Call tag's action handler
            m_tags.value(uid)->actionHandler();
        }
        else if(fileID == 0xB3) /// Tag location message
        {
//            /// Check if ATT Timer is running
//            /// @todo If it's not do we just ignore the message?
//            if(m_attTimer->isActive())
//            {
                /// Check if there is enough data in the message to parse from
                if(aofData.length() < 3) return;
                /// Get the tag's current content serial number from the message data and update the Tag object's value
                quint16 contentSerialNo = qFromBigEndian<quint16>((uchar*)aofData.data());
                ((SC_Tag*)m_tags.value(uid))->setContentSerialNo(contentSerialNo);
                /// Update the lowest serial number variable
                if(m_tempLowestSerNum > contentSerialNo)
                {
                    m_tempLowestSerNum = contentSerialNo;
                }

                /// Get the tag's currently shown screen number from the message data
                quint8 currentScreen = aofData.data()[2];

                /// Extract the (possible) beacon data from the message
    //            int beaconCount = (aofData.length() - 3) / 3;
                for(int i = 3; i+2 < aofData.length(); i+=3)
                {
                    quint16 vid = qFromBigEndian<quint16>((uchar*)(aofData.data() + i));
                    qint8 rssi = aofData.data()[i+2];
                }
//            }
        }
        else if(fileID == 0x91) /// Beacon AoF
        {
            /// @todo parse data from message and do stuff with it
        }
    }
    /// Check if this was a TX Done message
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_TXDone)
    {
        /// @todo Create an enum for all the different Agaidi ISF files
        if(((MPipe_Agaidi_TXDone*)(&receivedMsg))->opCode() == QueryAPI::Opcode_AoF
                && ((MPipe_Agaidi_TXDone*)(&receivedMsg))->commandData() == 0xA0)     /// Sync message
        {
            /// Reset lowest serial number variable
            m_tempLowestSerNum = 0xFFFFFFFF;
            /// Empty the temp Content Actions if it's not empty
            while(!m_tempContentActions.isEmpty())
            {
                delete m_tempContentActions.takeAt(0);
            }
//            /// Check if ATT timer is already running (shouldn't be)
//            if(!m_attTimer->isActive())
//            {
//                m_attTimer->start();
//            }
//            else
//            {
//                /// @todo Timer already running, what should we do?
//            }
        }
        else if( ( ((MPipe_Agaidi_TXDone*)(&receivedMsg))->opCode()      == QueryAPI::Opcode_AoF
                && ((MPipe_Agaidi_TXDone*)(&receivedMsg))->commandData() == 0xA9 )                      /// ATT
                 ||
                 ( ((MPipe_Agaidi_TXDone*)(&receivedMsg))->opCode()      == QueryAPI::Opcode_ApplicationShell
                && ((MPipe_Agaidi_TXDone*)(&receivedMsg))->commandData() == Client::UploadDataPort ))   /// Upload content shell command
        {

//        }
//        else if(((MPipe_Agaidi_TXDone*)(&receivedMsg))->opCode() == QueryAPI::Opcode_ApplicationShell
//                && ((MPipe_Agaidi_TXDone*)(&receivedMsg))->commandData() == Client::UploadDataPort)
//        {
            /** @todo
              * Do these messages come here or are they handled in the Action's own handler? :(
              */
            if(m_tempContentActions.isEmpty())
            {
                m_contentList.unlockContent();
            }
            else
            {
                /// Delete done action
                delete m_tempContentActions.at(0);
                /// If there are more actions in the list, run the next one
                if(!m_tempContentActions.isEmpty())
                {
                    m_tempContentActions.at(0)->run();
                }
            }
        }
    }
    /// Check if this was a ATT Request message
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_ATTRequest)
    {
        /** Create a local ISFB Write AP Action to write ATT file
          * Then, if needed, create X amount of Upload content Actions to send data to tags
          * All of this based on data received from Tag AoFs received after the sync TX Done
          */

        /// Check if we received any AoFs
        if(m_tempLowestSerNum != 0xFFFFFFFF)
        {
            m_tempContentActions = m_contentList.getActions((quint16)m_tempLowestSerNum,3);
            foreach (Action *action, m_tempContentActions)
            {
                ((UploadContentAction*)action)->setBroadcast(true);
                ((UploadContentAction*)action)->setLocal(true);
            }
        }
        /// Create AP Action that writes the ATT file
        QMap<quint8, QByteArray> attDataArray;
        QByteArray attData;
        /// Check if there is new content to send
        if(m_tempContentActions.count())
        {
            /// The serial number of the first content we are sending
            quint16 firstSerial = ((UploadContentAction*)m_tempContentActions.at(0))->packetSerialNumber();
            attData.append(*((quint8*)(&firstSerial)+1));
            attData.append(*(quint8*)&firstSerial);
        }
        else
        {
            /// No new content
            attData.append((char)0);
            attData.append((char)0);
        }
        /// The number of content packages we are sending
        attData.append(m_tempContentActions.count());
        /// Command
        attData.append((char)0);  /// @todo Find out what the commands are!
        /// Tag VID's and data numbers
//            attData.append(0);

        attDataArray.insert(0xA9, attData);
        ISFBAction *action = new ISFBAction(true, m_apID, "", attDataArray, 1);
        m_tempContentActions.prepend(action);
    }
    /// Check if this was a Beacon listen done message
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_BeaconListenDone)
    {

    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Message received from DASH7Client interface. DirID:" << QString::number(receivedMsg.DirectiveID(), 16)
                 << " DirCMD:" << QString::number(receivedMsg.DirectiveCMD(), 16);
    }
}

void SC1_Core::attElapsed()
{
    /// @todo Get data from somewhere!
    QByteArray data;
    m_server->writeToISF(0xA9, 0, data);
}

//void SC1_Core::actionHandler(/*Action *action*/)
//{
//    foreach (Action *a, m_apActions)
//    {
//        /// Get the next undone action
//        if(!a->isDone())
//        {
////            m_comm->setFlags(0x80);
////            m_comm->setFlagMask(0x80);
//            /// Run the action
//            a->run();
//            return;
//        }
//    }
//}

void SC1_Core::newContent(QVariant content)
{
//    qDebug() << content.toString();

    QVariantList contents = content.toMap().value("Contents").toList();

    QMap<quint16, UploadContentAction*> tempList;
    foreach(QVariant content, contents)
    {/*
        Client::ContentDataType contentType = (Client::ContentDataType)content.toMap().value("Type").toInt();
        quint8 contentNumber                = content.toMap().value("Type").toUInt();*/

        /// Must create a "dummy" wrapper for the QVariant so that the ContentUploadAction constructor parses it correctly
        QVariantMap temp;
        temp.insert("ContentUpload", content);
        UploadContentAction *action = new UploadContentAction(temp);
        tempList.insert(action->packetSerialNumber(), action);
    }

    if(!tempList.isEmpty())
    {
        m_contentList.addContent(tempList);
    }
}

//void SC1_Core::newRules(QVariant rules)
//{

//}




