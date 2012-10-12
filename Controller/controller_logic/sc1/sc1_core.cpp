#include "sc1_core.h"

SC1_Core::SC1_Core(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                   BackendRESTConnection *backend, QString apID, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, apID, parent)
{
    m_tagVoltageBase = 4.0 / 0xFF;
//    m_lowestTagRevNum.first = "";
//    m_lowestTagRevNum.second = 0xFFFFFFFF;
//    m_appState = NormalOperation;
//    m_commState = Idle;
//    m_cycleUnsentPacketCount = 0;
    /// Reset Sync & ATT
    this->writeSync(false, false, 0);
    this->writeATT(0, 0, 0xFF);

    m_maxPacketCount = 5;
    m_appStateMachine  = new ApplicationStateMachine(this);
    m_commStateMachine = new DASH7CommunicationStateMachine(this);

    m_appStateMachine->setup(&m_contentList, m_commStateMachine, &m_tempContentList);
    m_commStateMachine->setup(m_appStateMachine, &m_outDatedDevicesList, &m_contentList);

    m_appStateMachine->start();
    m_commStateMachine->start();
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
                if(m_backendRequests.count() < m_maxBackendRequests)
                {
                    /// We don't have a separate Action class for the GetContentAction, instead we just query the backend for the content here and now
                    /// The Action is deleted from the backend in the response handler!
                    RESTRequest *request = new RESTRequest();
                    m_backend->getContent(m_apID, m_contentList.highestRevision(), request);
                    /// Add the Action ID to the request parameters as well so we can delete the Action in the response Handler
                    request->parameters.append(a.toMap().value("ActionSerialNumber").toString());
                    QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                    request->timer.start();
                    m_backendRequests.append(request);
                }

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
        QString id = aof->getID();
        /// Prepend zeroes to uid if needed
//        while(id.length() < 8) id.prepend("0");
        qint8 rssi  = aof->getRSSI();
        /// Get AoF data
        QByteArray aofData;
        quint8     fileID;
        quint8     offset;
        if(!aof->getPayloadData(fileID, offset, aofData))
        {
            /// Failed to extract AoF data from message (erroneous message?). Ignore message
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Erroneous Announcement of file message received from tag UID:" << id << "Ignoring";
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
            this->updateTagStatus(id, aof->getRSSI(), voltage);
//            float voltage = tag->getVoltageBase() * (float)aof->getVoltage();
//            emit sendTagVoltageToBackend(uid, voltage);
//            emit sendTagStatusToBackend(uid, aof->getRSSI(), voltage);

            /// Call tag's action handler
//            m_tags.value(uid)->actionHandler();
        }
        else if(fileID == 0xB3) /// Tag location message
        {
            /// Check states
            /// @todo Check the App state machine state as well
            QSet<QAbstractState*> currentCommState = m_commStateMachine->m_commStateMachine->configuration();
            QSet<QAbstractState*> currentAppState  = m_appStateMachine->m_appStateMachine->configuration();
            if(currentCommState.contains(m_commStateMachine->m_aofReceiveState) && currentAppState.contains(m_appStateMachine->m_normalOperationState))
            {
                /// Check if there is enough data in the message to parse from
                if(aofData.length() < 5)
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tag location AOF corrupted, not enough data to parse from.";
                    return;
                }
                /// Get the tag's current content serial number from the message data and update the Tag object's value
                quint16 contentRevNo = qFromBigEndian<quint16>((uchar*)aofData.data());

                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tag current revision:" << contentRevNo;

                if(contentRevNo < m_contentList.highestRevision())
                {
                    QString vid = id.left(2) + id.right(2);
                    m_outDatedDevicesList.insertTag(vid, contentRevNo);

                    /// Update m_commStateMachine::m_revisionToSend if this is the lowest received rev num
                    int lowestRev = m_outDatedDevicesList.getLowestRevision();
                    if(lowestRev == -1 || contentRevNo <= lowestRev)
                    {
                        m_commStateMachine->m_revisionToSend = contentRevNo;
                    }
                }

                /// Parse tag data from message
                quint8 currentScreen = aofData.data()[2];
                quint8 locationCount = ((quint8)aofData.data()[3] & 0xF0) >> 4;
                float voltage        = (quint8)aofData.data()[4] * m_tagVoltageBase;
                /// Send tag status to backend
//                this->updateTagStatus(id, rssi, voltage);

                /// Extract the (possible) beacon data from the message
                for(int i = 5; i+4 < aofData.length(); i+=4)
                {
                    quint8  areaNum   = (quint8)aofData.data()[i];
                    quint8  percent   = (quint8)aofData.data()[i+1];
                    quint16 beaconVID = qFromBigEndian<quint16>((uchar*)(aofData.data() + i + 2));
                    locationCount--;
//                    qint8 rssi = aofData.data()[i+2];
                }
                if(locationCount != 0) qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Location count value was different than the actual amount of location data in the location AoF message.";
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
//            /// Reset lowest rev number variable
//            m_lowestTagRevNum.first = "";
//            m_lowestTagRevNum.second = 0xFFFFFFFF;
//            /// New communication cycle, reset packet count variable
//            m_cycleUnsentPacketCount = 0;

//            /// Change state (Can we force it like this or should we check the current state first?)
//            m_commState = WaitForBeacons;
        }
        else if( ( ((MPipe_Agaidi_TXDone*)(&receivedMsg))->opCode()      == QueryAPI::Opcode_AoF
                && ((MPipe_Agaidi_TXDone*)(&receivedMsg))->commandData() == 0xA9 )                      /// ATT
//                 ||
//                 ( ((MPipe_Agaidi_TXDone*)(&receivedMsg))->opCode()      == QueryAPI::Opcode_ApplicationShell
//                && ((MPipe_Agaidi_TXDone*)(&receivedMsg))->commandData() == Client::UploadDataPort ))   /// Upload content shell command
                 )
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "TX Done ATT";
//            if(m_commState == UploadContents)
//            {
                /// We don't need to send anything here anymore, the contents are now written to ISFB files in the gateway and it handles the sending automatically
//                /// The Content might not be sent as an Action in the future, so we only change the m_commState to the Idle state atm.
//                m_commState = Idle;
//                /// Run the actionHandler, the proper action SHOULD be in the front of the list
//                this->actionHandler();
//            }
        }
        else if(((MPipe_Agaidi_TXDone*)(&receivedMsg))->opCode() == QueryAPI::Opcode_ApplicationShell
                && ((MPipe_Agaidi_TXDone*)(&receivedMsg))->commandData() == Client::UploadDataPort)     /// UploadContentMessage
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "TX Done UploadContent";
            /// Check state
//            if(m_commState == UploadContents)
//            {
//                /// Check the unsent packet count
//                if(m_cycleUnsentPacketCount == 1)
//                {
//                    /// decrement counter
//                    m_cycleUnsentPacketCount--;
//                    /// All packets sent in this cycle, change state
//                    m_commState = Idle;
//                    /// Check app state, if it's SendNewContent check if we have just sent all new content
//                    if(m_appState == SendNewContent)
//                    {

//                    }
//                }
//                else if(m_cycleUnsentPacketCount > 1)
//                {
//                    /// decrement counter
//                    m_cycleUnsentPacketCount--;
//                }
//                else /// m_cycleUnsentPacketCount == 0
//                {
//                    /// An unknown packet was sent?
//                }
//            }
        }
    }
    /// Check if this was a ATT Request message
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_ATTRequest)
    {
        emit attRequestReceived();
//        /// Check state
//        if(m_commState == ReceiveTagLocations)
//        {
//            /** Create a local ISFB Write AP Action to write ATT file                            *
//              * Then, if needed, create X amount of Upload content Actions to send data to tags  *
//              * All of this based on data received from Tag AoFs received after the sync TX Done */

////            QList<ContentPacket> tempContentPackets;
//            m_tempContentPackets.clear();
//            bool skip = false;
//            /// Check the application state
//            if(m_appState == SendNewContent)
//            {
//                /// Ignore all received revision numbers and just send the new content received from the backend
//                /// Force the skip variable to be false, all new content SHOULD(!) be consecutive
//                /// This is done because new content is always sent to all tags and tags that are not up-to-date could get screwed up if force new content to them
//                skip = false;
//            }
//            else if(m_appState == NormalOperation)
//            {
//                /// Send data according to revision info received from tags

//                /// Check if we received any AoFs
//                if(m_lowestTagRevNum.first.length() != 4 && m_lowestTagRevNum.second != 0xFFFFFFFF)
//                {
//                    m_tempContentPackets = m_contentList.getPackets((quint16)m_lowestTagRevNum.second,m_maxPacketCount,&skip);
//                }
//            }

//            m_cycleUnsentPacketCount = m_tempContentPackets.count();

//            /// Create AP Action that writes the ATT file
//    //        QMap<quint8, QByteArray> attDataArray;
//            QByteArray attData;
//            /// Check if there is new content to send
//            if(m_tempContentPackets.isEmpty())
//            {
//                /// No new content
//                attData.append((char)0);
//                attData.append((char)0);
//            }
//            else
//            {
//                /// The serial number of the first content we are sending
//                quint16 firstSerial = m_tempContentPackets.at(0).packetRevisionNumber();
//                attData.append(*((quint8*)(&firstSerial)+1));
//                attData.append(*(quint8*)&firstSerial);
//            }
//            /// The number of content packages we are sending
//            attData.append(m_tempContentPackets.count());
//            /// Command
//            /// @todo Check other commands also
//            if(skip && !m_tempContentPackets.isEmpty())
//            {
//                attData.append((char)0x04);  /// 0x04 == Skip revision number
//                /// Tag VID's and data numbers
//                attData.append((quint8)m_lowestTagRevNum.first.left(2).toUShort(NULL, 16));
//                attData.append((quint8)m_lowestTagRevNum.first.right(2).toUShort(NULL, 16));
//                quint16 firstSerial = m_tempContentPackets.at(0).packetRevisionNumber();
//                attData.append(*((quint8*)(&firstSerial)+1));
//                attData.append(*(quint8*)&firstSerial);
//            }
//            else
//            {
//                attData.append((char)0xFF);  /// 0xFF == no command
//            }

//    //        attDataArray.insert(0xA9, attData);
//            /// There's really no need to fuss about with Actions here, we can just call the write method on the DASH7Server straight, it's synchronous!
//    //        ISFBAction action(true, m_apID, "", attDataArray, 1);
//    //        action.setRemote(false);
//    //        action.run();
//            if(m_server->writeToISF(0xA9, 0, attData))
//            {
//                if(!m_tempContentPackets.isEmpty())
//                {
//                    /// Write content data to gateway ISF file(s)


//                    /// Change state
//                    m_commState = UploadContents;


////                    /// @todo MAKE SURE THERE ISN'T ANOTHER AP ACTION RUNNING!!
////                    UploadContentAction *action = new UploadContentAction(m_tempContentPackets);
////                    /// Connect actionDone signal
////                    QObject::connect(action, SIGNAL(actionDone(QString, bool)), this, SLOT(apActionDone(QString,bool)));
////                    /// Connect uploadRSSI signal
////            //        QObject::connect(action, SIGNAL(uploadRSSI(qint8)), this, SLOT(updateRSSI(QString,qint8)));
////                    /// Connect uploadRawStatus signal
////            //        QObject::connect(action, SIGNAL(uploadRawStatus(qint8,qint16)), this, SLOT(updateTagStatus(QString,qint8,float)));
////                    /// Connect actionFailed signal
////                    QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(apActionFailed(QString,bool,QString,QString)));
////                    /// @todo Should this action be stored somewhere else than the AP ActionQueue?
////                    m_apActions.prepend(action);
//                }
//                else
//                {
//                    /// No new content to send, write sync (if needed?)
////                    writeSync();
//                    /// Change state
//                    m_commState = Idle;
//                }
//            }
//            else
//            {
//                /// Failed to write ATT, change state to Idle (don't write sync?)w
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Warning. Failed to write ATT ISF";
//                m_commState = Idle;
//            }
//        }
    }
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_LogISF)
    {
        /// Check if this was a Beacon listen done message
        if( ((MPipe_Agaidi_LogISFFile*)&receivedMsg)->isfID() == 0xB0)   /// 0xB0 == List of received beacons
        {
            /// @todo Do something with the beacon data
            emit beaconDataReceived();
//            /// Check current state
//            if(m_commState == WaitForBeacons)
//            {
//                /// Now we can send a message to beacons if we need
//                /// Change state (We can change the state here because according to Antti the gateway will always send this message to me, even if it doesn't receive any beacon messages
//                m_commState = ReceiveTagLocations;
//            }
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
    QVariantList contents  = content.toMap().value("Packages").toList();
    QVariantList revisions = content.toMap().value("ActiveContentRevisions").toList();

    QList<quint16> activeRevisions;

    /// Parse the active revisions list
    foreach(QVariant rev, revisions)
    {
        bool ok = true;
        quint16 tempRev = rev.toUInt(&ok);
        if(ok) activeRevisions.append(tempRev);
    }

    QMap<quint16, ContentPacket*> tempList;
    foreach(QVariant content, contents)
    {
        ContentPacket *packet = new ContentPacket(content);
        tempList.insert(packet->packetRevisionNumber(), packet);
    }

    /// Check if we can add the new content to the ContentList or not
//    if(m_appState == NormalOperation/* || m_appState == NotUpToDate*/)
    QSet<QAbstractState*> currentAppState = m_appStateMachine->m_appStateMachine->configuration();
    if(m_tempContentList.isEmpty() && currentAppState.contains(m_appStateMachine->m_normalOperationState))
    {
        /// delete obsolete content
        if(!activeRevisions.isEmpty() && !tempList.isEmpty())
        {
            m_contentList.deleteObsoleteContent(activeRevisions);
            m_contentList.addContent(tempList);
//            m_commStateMachine->m_revisionToSend = m_contentList.highestRevision(); /// @test
//            this->writeSync(false, false, m_contentList.highestRevision());         /// @test
            return true;
        }
        else
        {
            /// Can this happen?
            return false;
        }
    }
    else
    {
        /// Add content to temp list QPair object that contains both the active revisions list and the content list
        QPair<QList<quint16>, QMap<quint16, ContentPacket*> > tempPair;
        tempPair.first = activeRevisions;
        tempPair.second = tempList;
        m_tempContentList.append(tempPair);
        return false;
    }
}

//void SC1_Core::apActionDone(const QString &actionID, bool local)
//{
//    /// Check if we have new content to send
////    if(m_newContentReceived)
////    {
//        /// Check if we sent some new content in this Action
//        foreach(Action *a, m_apActions)
//        {
//            if(a->actionID() == actionID)
//            {
//                if(a->type() == Action::ContentActionType && ((ContentAction*)a)->contentActionType() == ContentAction::UploadContentActionType)
//                {
//                    /// Update the m_latestSentNewSerialNum variable
////                    m_latestSentNewRevNum = ((UploadContentAction*)a)->contentPackets().last().packetSerialNumber();
//                    /// Check if we have sent all of the new content
////                    if(m_latestSentNewRevNum == m_contentList.latestSerialNumber()) m_newContentReceived = false;

//                    /// The Action we were looking for was found, no need to go through the other Actions
//                    break;
//                }
//                else
//                {
//                    /// The done Action was not an UploadContentAction, no need to go through the other Actions
//                    break;
//                }
//            }
//        }
////    }
//    /// Call the base class apActionDone method
//        ControllerCore::apActionDone(actionID, local);
//}

bool SC1_Core::writeSync(bool tagListen, bool beaconListen, quint16 revision)
{
    QByteArray temp;
    if(tagListen && beaconListen)
    {
        temp.append((char)(0x80 + 0x40));  /// flags, "beacon listen" & "tag listen"-bits on
    }
    else if(tagListen)
    {
        temp.append((char)0x40);  /// flags, "tag listen"-bit on
    }
    else if(beaconListen)
    {
        temp.append((char)0x80);  /// flags, "beacon listen"-bit on
    }
    else
    {
        temp.append((char)0);  /// flags, "beacon listen" & "tag listen"-bits on
    }
    temp.append(*((quint8*)(&revision)+1));
    temp.append(*(quint8*)&revision);

    if(m_server->writeToISF(0xA0, 3, temp))
    {
//        /// Test if the write was successtul
//        QByteArray tempp;
//        m_server->readFromISF(0xA0, 0, 6, tempp);
//        qDebug() << tempp;

        /// Write successful, send signal?
        emit syncWritten();
        return true;
//        /// Write was successful, change content state
//        m_appState = WaitingForNCSyncConfirmation;
//        /// Connect syncSent signal
//        QObject::connect(this, SIGNAL(syncSent()), this, SLOT(newContentSyncSent()));
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to write sync data!";
        return false;
    }

//    /// Check state
//    switch(m_appState)
//    {
//        case WriteNewContentSync:
//        {
//            QByteArray temp;
//            temp.append((char)0x40);  /// flags, "tag listen"-bit on
//            quint16 tempRevNum = m_contentList.latestRevisionNumber();
//            temp.append(*((quint8*)(&tempRevNum)+1));
//            temp.append(*(quint8*)&tempRevNum);
//            if(m_server->writeToISF(0xA0, 3, temp))
//            {
//                /// Write was successful, change content state
//                m_appState = WaitingForNCSyncConfirmation;
//                /// Connect syncSent signal
//                QObject::connect(this, SIGNAL(syncSent()), this, SLOT(newContentSyncSent()));
//            }
//            else
//            {
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to write New content sync data!";
//            }
//        }
//        break;

//        case WriteShowScreenSync:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Warning. Force show screen is unimplemented atm!";
//        break;

//        case SendNewContent:
//        {
//            /// We come here only when we want to return to UpToDate state (?)
//            QByteArray temp;
//            temp.append((char)0x00);  /// flags, all bits off

//            /// Revision number SHOULD be up to date, so we won't write that here (and even if it weren't we would write it only in the WriteNewContentSync-state)
////            quint16 tempRevNum = m_contentList.latestRevisionNumber();
////            temp.append(*((quint8*)(&tempRevNum)+1));
////            temp.append(*(quint8*)&tempRevNum);

//            if(m_server->writeToISF(0xA0, 3, temp))
//            {
//                /// Write was successful, change content state
//                m_appState = NormalOperation;
//            }
//            else
//            {
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to reset Sync ISF";
//            }
//        }
//        break;

//        default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to write Sync file. Wrong state.";
//        break;
    //    }
}

bool SC1_Core::writeATT(quint16 revnum, quint8 packetCount, quint8 command, const QList<QPair<QString, quint16> > *data)
{
    /// Create a local ISFB Write AP Action to write ATT file
    QByteArray attData;
    /// First sent revision number
    attData.append(*((quint8*)(&revnum)+1));
    attData.append(*(quint8*)&revnum);
    /// Get the number of data "rows" and OR it to the packetCount variable
    if(data)
    {
        quint8 temp = data->count();
        packetCount |= temp << 3;
    }
    /// The amount of content packets we are sending
    attData.append(packetCount);
    /// Possible command byte
    attData.append(command);
    /// Data related to the command
    if(data)
    {
        for(int i = 0; i < data->count(); i++)
        {
            /// Make sure that the VID is 4 characters long (in hexadecimal)
//            QByteArray temp = data->at(i).first.toAscii();
//            while(temp.length() < 4) temp.prepend("0");
//            for(int i = 0; i < temp.length(); i++)
//            {
//                attData.append(QByteArray::fromHex(temp.data()[i]); /// VID
//            }

            attData.append(QByteArray::fromHex(data->at(i).first.toAscii()));

            quint16 tempData = data->at(i).second;
            attData.append(*((quint8*)(&tempData)+1));  /// Actual data
            attData.append(*(quint8*)&tempData);
        }
    }
    /// Write ISF
    return m_server->writeToISF(0xA9, 0, attData);
}


bool SC1_Core::writeContentToSend(const QList<ContentPacket> &data)    /// @todo Add support for other shell command ports than data send! (Separate methods for those, most likely)
{
    /// @todo check shellDataToSRAM return values and do something with them
    for(int i = 0; i < data.count(); i++)
    {
        m_server->shellDataToSRAM(i, Client::UploadDataPort, Client::UploadDataPort, data.at(i).toByteArray());
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Wrote shell data to SRAM, packet revision number" << data.at(i).packetRevisionNumber();
//        QByteArray temp;
//        m_server->readFromISF(0, 0, 2, temp);
//        for(int i = 0; i < temp.count(); i++)
//        {
//            qDebug() << (int)temp.data()[i];
//        }
    }
    return true;
}

//void SC1_Core::newContentSyncSent()
//{
//    /// Disconnect signal immediately
//    QObject::disconnect(this, SIGNAL(syncSent()), this, SLOT(newContentSyncSent()));
//    /// Change application state
//    m_appState = SendNewContent;
//}



