#include "sc1_core.h"

SC1_Core::SC1_Core(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                   BackendRESTConnection *backend, QString apID, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, apID, parent)
{
//    m_att = 300;
    m_tagVoltageBase   = 4.0 / 0xFF;
    m_lowestTagRevNum = 0xFFFFFFFF;
    m_contentState = UpToDate;
    m_commState    = Idle;
//    m_newContentReceived = false;
}


void SC1_Core::newActions(const QVariant &actionsJSON)
{
    foreach(QVariant a, actionsJSON.toList())
    {
        /** @todo There is something funky in the JSON.
          * There is an "extra level" in the array that we receive so we have to jump through hoops a bit here to get the actual QVariant that we want
          * Figure out with Shahin how to fix this in the backend if possible.
          * @note No need to fix the JSON, the data format will be changed to BSON in the future and it will have a much better parser class(es) and everything */
        a = a.toMap().begin().value();

        QString targetID = a.toMap().value("TargetDeviceID").toString().toUpper();

        /// Check if target is this AP
        /// @todo Find out if AP id's are the same format as tag UID's
        /// @todo Backend: In AP Actions "TargetDeviceID" should be same as "AccessPoint"!
//        if(targetID.toULongLong(NULL, 16) == m_apID)
        if(a.toMap().value("AccessPoint").toString() == m_apID)
        {
            /// Update m_latestActionID
            /// @todo HANDLE INT OVERFLOW!
            if(a.toMap().value("ActionSerialNumber").toString().toULongLong(/*0,16*/) >= m_latestActionID + 1)
            {
                m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
            }

            foreach (Action *apAction, m_apActions)
            {
                /// Check if we already have this action in the list
                if(a.toMap().value("ActionSerialNumber").toString() == apAction->actionID())
                {
                    /// Action was already in the list, start next loop iteration
                    continue;
                }
            }

            /// Check if this is a proper an accepted action for this type of AP and if it is then construct it
            if(a.toMap().value("ActionType").toInt() == Action::ContentActionType && a.toMap().value("ContentActionType") == ContentAction::GetContentActionType)  /// GetContentAction
            {
                /// We don't have a separate Action class for the GetContentAction, instead we just query the backend for the content here and now
                /// The Action is deleted from the backend in the response handler!
                RESTRequest *request = new RESTRequest();
                m_backend->getContent(m_apID, m_contentList.latestRevisionNumber(), request);
                /// Add the Action ID to the request parameters as well so we can delete the Action in the response Handler
                request->parameters.append(a.toMap().value("ActionSerialNumber").toString());
                QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                request->timer.start();
                m_backendRequests.append(request);

//                Action *action = new GetContentAction(a.toMap());
//                /// Set interface objects
//                ((GetContentAction*)action)->setInterfaceObjects(m_backend);
//                /// Set current serial number
//                ((GetContentAction*)action)->setCurrentSerialNum(m_contentList.currentSerialNumber());
//                /// Connect signals
//                QObject::connect(action, SIGNAL(newContent(QVariant)), this, SLOT(newContent(QVariant)));
////                QObject::connect(action, SIGNAL(newRules(QVariant)), this, SLOT(newRules(QVariant)));
//                QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(apActionDone(QString,bool)));
//                m_apActions.append(action);

//                /// Run action handler
//                this->actionHandler();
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


//void SC1_Core::newActions(const QVariant &actionsJSON)
//{

////    QVariantList isfbWriteActions   = actionsJSON.toMap()["ISFBWriteAction"].toList();
////    QVariantList imageChangeActions = actionsJSON.toMap()["ImageChangeAction"].toList();

//    QVariantList actions = actionsJSON.toMap().value("ISFBWriteAction").toList();
//    actions.append(actionsJSON.toMap().value("ImageChangeAction").toList());
//    actions.append(actionsJSON.toMap().value("APAction").toList());
//    actions.append(actionsJSON.toMap().value("ContentAction").toList());


//    foreach(QVariant a, actions)
//    {
//        Action *action;
//        QString targetID = a.toMap().value("TargetID").toString();

//        /// Check if target is this AP
//        /// @todo Find out if AP id's are the same format as tag UID's
//        if(targetID.toULongLong(NULL, 16) == m_apID)
//        {
//            foreach (Action *apAction, m_apActions)
//            {
//                /// Check if we already have this action in the list
//                if(a.toMap().value("ActionID").toString() == apAction->actionID())
//                {
//                    /// Action was already in the list, start next loop iteration
//                    continue;
//                }
//            }

//            /// Check if this is a proper an accepted action for this type of AP and if it is then construct it
//            if(a.toMap().value("ActionType").toInt() == 4 && a.toMap().value("ContentType") == 3)  /// GetContentAction
//            {
//                action = new GetContentAction(a.toMap());
//                /// Set interface objects
//                ((GetContentAction*)action)->setInterfaceObjects(m_backend);
//                /// Connect signals
//                QObject::connect(action, SIGNAL(newContent(QVariant)), this, SLOT(newContent(QVariant)));
//                QObject::connect(action, SIGNAL(newRules(QVariant)), this, SLOT(newRules(QVariant)));
//                m_apActions.append(action);
//            }
//            else
//            {
//                /// ERROR
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown or unsupported Action received from backend. Ignoring";
//            }
//        }
//        else
//        {
//            /// No tag specific actions for this Controller type!
//            /// @todo inform backend of erroneous Action
//        }
//    }
//}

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
        qint8 rssi  = aof->getRSSI();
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

//        /// Check if we have this tag in the tag list
//        if(!m_tags.contains(uid))
//        {
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Announcement of file message received from an new tag. UID:" << uid;
//            /// New tag found, inform backend
////            emit newTagFound(uid);

//            /// Add new tag to list
//            Tag* tag = new Tag(uid, m_endpoint, m_comm, m_client, m_server, m_display);
//            /// Connect deleteActionFromBackend signal
//            QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SIGNAL(actionDone(QString)));
//            m_tags.insert(uid, tag);
//        }

        /// Check what file was sent in AoF
        if(fileID == 0x20)  /// Normal AoF (flags & voltage) Do we ever get these in the SC case?
        {
            /// Send tag status data to backend
//            emit sendTagRSSIToBackend(uid, aof->getRSSI());
            /// Calculate voltage from received relative value
            float voltage = m_tagVoltageBase * (float)aofData.data()[1];
            this->updateTagStatus(uid, aof->getRSSI(), voltage);
//            float voltage = tag->getVoltageBase() * (float)aof->getVoltage();
//            emit sendTagVoltageToBackend(uid, voltage);
//            emit sendTagStatusToBackend(uid, aof->getRSSI(), voltage);

            /// Call tag's action handler
//            m_tags.value(uid)->actionHandler();
        }
        else if(fileID == 0xB3) /// Tag location message
        {
            /// Check state
            if(m_commState == ReceiveTagLocations)
            {
                /// Check if there is enough data in the message to parse from
                if(aofData.length() < 5)
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tag location AOF corrupted, not enough data to parse from.";
                    return;
                }
                /// Get the tag's current content serial number from the message data and update the Tag object's value
                quint16 contentSerialNo = qFromBigEndian<quint16>((uchar*)aofData.data());
//                ((SC_Tag*)m_tags.value(uid))->setContentSerialNo(contentSerialNo);
                /// Update the lowest serial number variable
                if(m_lowestTagRevNum > contentSerialNo)
                {
                    m_lowestTagRevNum = contentSerialNo;
                }

                /// Parse tag data from message
                quint8 currentScreen = aofData.data()[2];
//                quint8 ctr_ptr       = aofData.data()[3];
                float voltage        = aofData.data()[4] * m_tagVoltageBase;
                /// Send tag status to backend
                this->updateTagStatus(uid, rssi, voltage);

                /// Extract the (possible) beacon data from the message
    //            int beaconCount = (aofData.length() - 3) / 3;
                for(int i = 6; i+4 < aofData.length(); i+=4)
                {
                    quint8  areaNum   = (quint8)aofData.data()[i];
                    quint8  percent   = (quint8)aofData.data()[i+1];
                    quint16 beaconVID = qFromBigEndian<quint16>((uchar*)(aofData.data() + i + 2));
//                    qint8 rssi = aofData.data()[i+2];
                }
            }
            else
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Received Tag location AOF in wrong state.";
            }
        }
        else if(fileID == 0x91) /// Beacon AoF
        {
            /// @todo parse data from the message and do stuff with it
            /// @obsolete We never get these directly. Instead the gateway collects them all and sends them all at once as a separate ALP msg (that is handled elsewhere)
        }
    }
    /// Check if this was a TX Done message
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_TXDone)
    {
        /// @todo Create an enum for all the different Agaidi ISF files
        if(((MPipe_Agaidi_TXDone*)(&receivedMsg))->opCode() == QueryAPI::Opcode_AoF
                && ((MPipe_Agaidi_TXDone*)(&receivedMsg))->commandData() == 0xA0)     /// Sync message
        {
            emit syncSent();
            /// Reset lowest serial number variable
            m_lowestTagRevNum = 0xFFFFFFFF;
            /// Empty the temp Content Actions if it's not empty
            m_tempContentPackets.clear();

            /// Change state (Can we force it like this or should we check the current state first?)
            m_commState = WaitForBeacons;
        }
        else if( ( ((MPipe_Agaidi_TXDone*)(&receivedMsg))->opCode()      == QueryAPI::Opcode_AoF
                && ((MPipe_Agaidi_TXDone*)(&receivedMsg))->commandData() == 0xA9 )                      /// ATT
//                 ||
//                 ( ((MPipe_Agaidi_TXDone*)(&receivedMsg))->opCode()      == QueryAPI::Opcode_ApplicationShell
//                && ((MPipe_Agaidi_TXDone*)(&receivedMsg))->commandData() == Client::UploadDataPort ))   /// Upload content shell command
                 )
        {
            /// Run the actionHandler, the proper action SHOULD be in the front of the list
            this->actionHandler();
//        }
//        else if(((MPipe_Agaidi_TXDone*)(&receivedMsg))->opCode() == QueryAPI::Opcode_ApplicationShell
//                && ((MPipe_Agaidi_TXDone*)(&receivedMsg))->commandData() == Client::UploadDataPort)
//        {
//            /** @todo
//              * Do these messages come here or are they handled in the Action's own handler? :(
//              */
//            if(m_tempContentChunks.isEmpty())
//            {
//                m_contentList.unlockContent();
//            }
//            else
//            {
//                /// Delete done action
//                delete m_tempContentChunks.at(0);
//                /// If there are more actions in the list, run the next one
//                if(!m_tempContentChunks.isEmpty())
//                {
////                    m_tempContentActions.at(0)->run();
//                }
//            }

        }
    }
    /// Check if this was a ATT Request message
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_ATTRequest)
    {
        /// Check state
        if(m_commState == ReceiveTagLocations)
        {
            /** Create a local ISFB Write AP Action to write ATT file
              * Then, if needed, create X amount of Upload content Actions to send data to tags
              * All of this based on data received from Tag AoFs received after the sync TX Done
              */

            /// Check if we received any AoFs
            if(m_lowestTagRevNum != 0xFFFFFFFF)
            {
                m_tempContentPackets = m_contentList.getChunks((quint16)m_lowestTagRevNum,3);
    //            foreach (ContentChunk *chunk, m_tempContentChunks)
    //            {
    //                ((UploadContentAction*)chunk)->setBroadcast(true);
    //                ((UploadContentAction*)chunk)->setLocal(true);
    //            }
            }
            /// Create AP Action that writes the ATT file
    //        QMap<quint8, QByteArray> attDataArray;
            QByteArray attData;
            /// Check if there is new content to send
            if(m_tempContentPackets.isEmpty())
            {
                /// No new content
                attData.append((char)0);
                attData.append((char)0);
            }
            else
            {
                /// The serial number of the first content we are sending
                quint16 firstSerial = m_tempContentPackets.at(0).packetSerialNumber();
                attData.append(*((quint8*)(&firstSerial)+1));
                attData.append(*(quint8*)&firstSerial);
            }
            /// The number of content packages we are sending
            attData.append(m_tempContentPackets.count());
            /// Command
            attData.append((char)0xFF);  /// 0xFF == no command @todo Find out what the other commands are!
            /// Tag VID's and data numbers
    //            attData.append(0);

    //        attDataArray.insert(0xA9, attData);
            /// There's really no need to fuss about with Actions here, we can just call the write method on the DASH7Server straight, it's synchronous!
    //        ISFBAction action(true, m_apID, "", attDataArray, 1);
    //        action.setRemote(false);
    //        action.run();
            if(m_server->writeToISF(0xA9, 0, attData))
            {
                if(!m_tempContentPackets.isEmpty())
                {
                    /// @todo MAKE SURE THERE ISN'T ANOTHER AP ACTION RUNNING!!
                    UploadContentAction *action = new UploadContentAction(m_tempContentPackets);
                    /// Connect actionDone signal
                    QObject::connect(action, SIGNAL(actionDone(QString, bool)), this, SLOT(apActionDone(QString,bool)));
                    /// Connect uploadRSSI signal
            //        QObject::connect(action, SIGNAL(uploadRSSI(qint8)), this, SLOT(updateRSSI(QString,qint8)));
                    /// Connect uploadRawStatus signal
            //        QObject::connect(action, SIGNAL(uploadRawStatus(qint8,qint16)), this, SLOT(updateTagStatus(QString,qint8,float)));
                    /// Connect actionFailed signal
                    QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(apActionFailed(QString,bool,QString,QString)));
                    /// @todo Should this action be stored somewhere else than the AP ActionQueue?
                    m_apActions.prepend(action);
                }
                else
                {
                    /// No new content to send, write sync (if needed?)
                }
            }
            m_tempContentPackets.clear();
        }
    }
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_LogISF)
    {
        /// Check if this was a Beacon listen done message
        if( ((MPipe_Agaidi_LogISFFile*)&receivedMsg)->isfID() == 0xB0)   /// 0xB0 == List of received beacons
        {
            /// Check current state
            if(m_commState == WaitForBeacons)
            {
                /// Change state (We can change the state here because according to Antti the gateway will always send this message to me, even if it doesn't receive any beacon messages
                m_commState == ReceiveTagLocations;
                /// Now we can send a message to beacons if we need
            }
        }
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Message received from DASH7Client interface. DirID:" << QString::number(receivedMsg.DirectiveID(), 16)
                 << " DirCMD:" << QString::number(receivedMsg.DirectiveCMD(), 16);
    }
}

//void SC1_Core::actionHandler()
//{
//    /// Check if there is already a running Action
//    if(m_pendingAction == NULL)
//    {
//        foreach (Action *a, m_apActions)
//        {
//            /// Get the next undone action
//            if(!a->isDone())
//            {
//                m_pendingAction = a;
//                /// Run the action
//                /// GetContentActions don't have their own handlers, we have to run the "manually"
//                if(a->type() == Action::ContentActionType && ((ContentAction*)(a))->contentActionType() == ContentAction::GetContentActionType)
//                {
//                    RESTRequest *request = new RESTRequest();
//                    m_backend->getContent(m_apID, m_contentList.currentSerialNumber(), request);
//                    QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
//                    request->timer.start();
//                    m_backendRequests.append(request);
//                    return;
//                }
//                else
//                {
//                    a->run();
//                    return;
//                }
//            }
//        }
//    }
//}

bool SC1_Core::newContent(const QVariant &content)
{

        QVariantList contents = content.toList();

        QList<quint16> activeRevisions; /// @todo get this list from the JSON QVariant
        QMap<quint16, ContentPacket*> tempList;
        foreach(QVariant content, contents)
        {
            ContentPacket *packet = new ContentPacket(content);
            tempList.insert(packet->packetSerialNumber(), packet);
        }

        /// Check if we can add the new content to the ContentList or not
        if(m_contentState == UpToDate || m_contentState == NotUpToDate)
        {
            /// delete obsolete content
        //    m_contentList.deleteObsoleteContent(activeRevisions);

            if(!tempList.isEmpty())
            {
                ///
                m_contentList.addContent(tempList);
                m_contentState = WriteNewContentSync;
            }
        }
        else
        {
            /// Add content to temp list
            QPair<QList<quint16>, QMap<quint16, ContentPacket*> > tempPair;
            m_tempContentList.append(tempPair);
        }
}

void SC1_Core::apActionDone(const QString &actionID, bool local)
{
    /// Check if we have new content to send
//    if(m_newContentReceived)
//    {
        /// Check if we sent some new content in this Action
        foreach(Action *a, m_apActions)
        {
            if(a->actionID() == actionID)
            {
                if(a->type() == Action::ContentActionType && ((ContentAction*)a)->contentActionType() == ContentAction::UploadContentActionType)
                {
                    /// Update the m_latestSentNewSerialNum variable
                    m_latestSentNewRevNum = ((UploadContentAction*)a)->contentPackets().last().packetSerialNumber();
                    /// Check if we have sent all of the new content
//                    if(m_latestSentNewRevNum == m_contentList.latestSerialNumber()) m_newContentReceived = false;

                    /// The Action we were looking for was found, no need to go through the other Actions
                    break;
                }
                else
                {
                    /// The done Action was not an UploadContentAction, no need to go through the other Actions
                    break;
                }
            }
        }
//    }
    /// Call the base class apActionDone method
        ControllerCore::apActionDone(actionID, local);
}

void SC1_Core::writeSync()
{
    /// Check state
    switch(m_contentState)
    {
        case WriteNewContentSync:
            QByteArray temp;
            temp.append((char)0x40);  /// flags, "tag listen"-bit on
            quint16 tempRevNum = m_contentList.latestRevisionNumber();
            temp.append(*((quint8*)(&tempRevNum)+1));
            temp.append(*(quint8*)&tempRevNum);
            if(m_server->writeToISF(0xA0, 3, temp))
            {
                /// Write was successful, change state
                m_contentState == WaitingForNCSyncConfirmation;
            }
            else
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to write New content sync data!";
            }
        break;

        case WriteShowScreenSync:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Warning. Force show screen is unimplemented atm!";
        break;

        case SendNewContent:
            /// We come here only when we want to return to UpToDate state (?)
            QByteArray temp;
            temp.append((char)0x00);  /// flags, all bits off

            /// Revision number SHOULD be up to date, so we won't write that here (and even if it weren't we would write it only in the WriteNewContentSync-state)
//            quint16 tempRevNum = m_contentList.latestRevisionNumber();
//            temp.append(*((quint8*)(&tempRevNum)+1));
//            temp.append(*(quint8*)&tempRevNum);

            if(m_server->writeToISF(0xA0, 3, temp))
            {
                /// Write was successful, change state
                m_contentState == UpToDate;
            }
            else
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to reset Sync ISF";
            }
        break;

        default:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to write Sync file. Wrong state.";
        break;

    }
}



