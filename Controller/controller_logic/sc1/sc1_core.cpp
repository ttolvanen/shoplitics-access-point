#include "sc1_core.h"

SC1_Core::SC1_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                   BackendRESTConnection *backend, QString apID, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, apID, parent)
{
    m_tagVoltageBase = 74.0 / 935.0;
//    m_lowestTagRevNum.first = "";
//    m_lowestTagRevNum.second = 0xFFFFFFFF;
//    m_appState = NormalOperation;
//    m_commState = Idle;
//    m_cycleUnsentPacketCount = 0;
    /// Reset Sync & ATT
    this->writeSync(false, false, 0);
    this->writeATT(0, 0, 0xFF);

    m_maxPacketsPerCycle = 5;
    m_appStateMachine  = new ApplicationStateMachine(this);
    m_commStateMachine = new DASH7CommunicationStateMachine(this);

    m_appStateMachine->setup(&m_contentList, m_commStateMachine, &m_tempContentList);
    m_commStateMachine->setup(m_appStateMachine, &m_outDatedDevicesList, &m_contentList);

    m_appStateMachine->start();
    m_commStateMachine->start();
    //    m_newContentReceived = false;
}

SC1_Core::SC1_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                   BackendRESTConnection *backend, const QVariantMap &data, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, data.value("SC1_Core").toMap(), parent),
    m_contentList(data.value("ContentList").toMap())
{
    QVariantMap coreData = data.value("SC1_Core").toMap();
    m_tagVoltageBase = 74.0 / 935.0;

    /// Reset Sync & ATT
    this->writeSync(false, false, 0);
    this->writeATT(0, 0, 0xFF);

    if(coreData.contains("MaxPacketsPerCycle"))
    {
        m_maxPacketsPerCycle = coreData.value("MaxPacketsPerCycle").toUInt();
    }
    else
    {
        m_maxPacketsPerCycle = 5;
    }

    /// Parse the temp content list
    if(coreData.contains("TempContentList"))
    {
        foreach(QVariant var, coreData.value("TempContentList").toList())
        {
            QList<quint16> tempActiveList;
            QMap<quint16, ContentPacket*> tempContentList;
            foreach(QVariant revnumVar, var.toMap().value("ActiveContents").toList())
            {
                tempActiveList.append(revnumVar.toUInt());
            }

            foreach(QVariant packetVar, var.toMap().value("ContentPackets").toList())
            {
                ContentPacket *packet = new ContentPacket(packetVar.toMap());
                tempContentList.insert(packet->packetRevisionNumber(), packet);
            }

            m_tempContentList.append(qMakePair(tempActiveList,tempContentList));
        }
    }

    /// newActions must be called here instead of the base class constructor because newActions is pure virtual in the base class
    /// and since this class isn't constructed yet it can't call this class' newActions
    this->newActions(coreData.value("APActions"));

    m_appStateMachine  = new ApplicationStateMachine(this);
    m_commStateMachine = new DASH7CommunicationStateMachine(this);

    m_appStateMachine->setup(&m_contentList, m_commStateMachine, &m_tempContentList, data.value("ApplicationStateMachine").toMap());
    m_commStateMachine->setup(m_appStateMachine, &m_outDatedDevicesList, &m_contentList);

    m_appStateMachine->start();
    m_commStateMachine->start();

    /// Query the backend for new content
//    /// @test Commmented for testing purposes
    RESTRequest *request = new RESTRequest(m_restRequestTimeout);
    m_backend->getContent(m_apID, m_contentList.highestRevision(), request);
    QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
    request->timer.start();
    m_backendRequests.append(request);
}


void SC1_Core::backendResponseHandler(int serverID, bool ok, quint32 requestID, QVariant responseData)
{
    if(serverID == 0)
    {
        if(!m_backendRequests.isEmpty())
        {
            /// Find the corresponding RESTRequest struct from the list
            RESTRequest *request = NULL;
            int i;
            for (i = 0; i < m_backendRequests.length(); i++)
            {
                if(m_backendRequests.at(i)->requestID == requestID)
                {
                    /// Request found, jump out of the for loop
                    request = m_backendRequests.at(i);
                    break;
                }
            }
            if(request == NULL)
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Could not find a RESTRequest object for a REST response";
                return;
            }

            /// Check the request type and handle the response accordingly
            /// @note Failed requests are not handled here, they are handled in the request timeout handler.
            ///       Therefore we only stop the request timer if the request is successful (or if we don't want to retry it).
            switch(request->requestType)
            {

                case BackendRESTConnection::PutSCTag:
                if(ok)
                {
                    request->timer.stop();
                    m_backendRequests.removeAll(request);
                    delete request;
                }
                break;

                case BackendRESTConnection::GetContent:
                if(ok)
                {
                    /// @todo Don't stop the timer until you check that the response data is OK!
                    request->timer.stop();
                    m_backendRequests.removeAll(request);
    //                if(m_backendRequests.count() < m_maxBackendRequests)
    //                {
                    if(request->parameters.count() >= 3)
                    {
                        /// Delete GetContentAction from the backend
                        RESTRequest *newreq = new RESTRequest();
                        /// The Action's ID is stored in the request parameters
                        m_backend->deleteAction(m_apID, request->parameters.at(2).toString(), newreq);
                        QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                        newreq->timer.start();
                        m_backendRequests.append(newreq);
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
                    }
    //                }
                    this->newContent(responseData);
                    delete request;
                }
                break;

                case BackendRESTConnection::PostRSSIRecords:
                if(ok)
                {
                    request->timer.stop();
                    m_backendRequests.removeAll(request);
                    delete request;
                }
                break;

                default:
                    /// Call base class method
                    ControllerCore::backendResponseHandler(serverID, ok, requestID, responseData);
                break;
            }
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Received an unexpected response from the backend";
        }
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Unsupported backend ID in backend response";
    }
}


void SC1_Core::newActions(const QVariant &actionsJSON)
{
    foreach(QVariant var, actionsJSON.toList())
    {
        /** @todo There is something funky in the JSON.
          * There is an "extra level" in the array that we receive so we have to jump through hoops a bit here to get the actual QVariant that we want
          * Figure out with Shahin how to fix this in the backend if possible.
          * @note No need to fix the JSON, the data format will be changed to BSON in the future and it will have a much better parser class(es) and everything */
        QVariant a = var.toMap().begin().value();

        QString targetID = a.toMap().value("TargetDeviceID").toString().toUpper();

        /// Check if target is this AP
        /// @todo Find out if AP id's are the same format as tag UID's
        /// @todo Backend: In AP Actions "TargetDeviceID" should be same as "AccessPoint"!
//        if(targetID.toULongLong(NULL, 16) == m_apID)
        if(a.toMap().value("AccessPoint").toString() == m_apID)
        {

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
                    /// Update m_latestActionID
                    /// @todo HANDLE INT OVERFLOW!
                    if(a.toMap().value("ActionSerialNumber").toString().toULongLong(/*0,16*/) >= m_latestActionID + 1)
                    {
                        m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
                    }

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
            else if(a.toMap().value("ActionType").toInt() == Action::GetAPParametersActionType)
            {
                if(m_backendRequests.count() < m_maxBackendRequests)
                {
                    /// Update m_latestActionID
                    /// @todo HANDLE INT OVERFLOW!
                    if(a.toMap().value("ActionSerialNumber").toString().toULongLong(/*0,16*/) >= m_latestActionID + 1)
                    {
                        m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
                    }

                    /// The GetAPParametersAction is handled similarly to the GetContentAction
                    RESTRequest *request = new RESTRequest();
                    m_backend->getAPParameters(m_apID, request);
                    /// Add the Action ID to the request parameters as well so we can delete the Action in the response Handler
                    request->parameters.append(a.toMap().value("ActionSerialNumber").toString());
                    QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                    request->timer.start();
                    m_backendRequests.append(request);
                }
            }
            else if(a.toMap().value("ActionType").toInt() == Action::APFirmwareActionType)
            {
                /// Update m_latestActionID
                /// @todo HANDLE INT OVERFLOW!
                if(a.toMap().value("ActionSerialNumber").toString().toULongLong(/*0,16*/) >= m_latestActionID + 1)
                {
                    m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
                }

                Action *action = new APFirmwareAction(a.toMap());
                /// Set interface objects, (only DASH7Client needed)
                action->setInterfaceObjects(NULL, m_client, NULL, NULL, m_server);
                /// Connect signals
                QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(apActionDone(QString,bool)));
                QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(apActionFailed(QString,bool,QString,QString)));
                QObject::connect(action, SIGNAL(saveAndReboot()), this, SLOT(shutDown()));
                m_apActions.append(action);
            }
            else if(a.toMap().value("ActionType").toInt() == Action::ISFBActionType)
            {
                /// Update m_latestActionID
                /// @todo HANDLE INT OVERFLOW!
                if(a.toMap().value("ActionSerialNumber").toString().toULongLong(/*0,16*/) >= m_latestActionID + 1)
                {
                    m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
                }

                Action *action = new ISFBAction(a.toMap());
                action->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display, m_server);
                QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(apActionDone(QString,bool)));
                QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(apActionFailed(QString,bool,QString,QString)));
                m_apActions.append(action);
            }
            else if(a.toMap().value("ActionType").toInt() == Action::ResetAPContentActionType)
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ResetAPContentAction received from backend";
                /// Update m_latestActionID
                /// @todo HANDLE INT OVERFLOW!
                if(a.toMap().value("ActionSerialNumber").toString().toULongLong(/*0,16*/) >= m_latestActionID + 1)
                {
                    m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
                }

                /// Reset the content here and delete the Action immediately
                this->resetContent();
                this->actionDone(a.toMap().value("ActionSerialNumber").toString());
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

    /// Call action handler(?)
    this->actionHandler();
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
        QString id = aof->getSenderID();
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

        if (fileID == 0xB0)     /// RSSI record/Beacon list message
        {
            /// @todo Should we have a separate (app) state where we accept these messages
            /// Check if there is enough data in the message to parse from
            if(aofData.length() < 8)
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "RSSI record/Beacon list AOF corrupted, not enough data to parse from.";
                return;
            }

            QVariantList rssiList;
            qint64 currentTime = QDateTime::currentMSecsSinceEpoch() / 1000;

            for(int i = 0; i < aofData.length(); i+=8)
            {
                QVariantMap rssiRecord;
                QString bvid;
                qint8 rssi;
                bvid = aofData.mid(i, 2).toHex().toUpper();
                rssi = aofData.data()[i+7];
                rssiRecord.insert("DeviceId", bvid);
                rssiRecord.insert("RssiValue", rssi);
                rssiRecord.insert("UnixTimeStamp", currentTime);

                /// Check if there already is an entry with this vid (shouldn't be!)
                foreach (QVariant record, rssiList)
                {
                    if(record.toMap().value("DeviceId") == rssiRecord.value("DeviceId"))
                    {
                        /// Duplicate found, clear rssiRecord and exit foreach loop
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING. Duplicate data found in a RSSI record/Beacon list message";
                        rssiRecord.clear();
                        break;
                    }
                }
                /// Check if we found a duplicate record, if not add record to to list
                if(!rssiRecord.isEmpty())
                {
                    rssiList.append(rssiRecord);
                }
            }

            if(!rssiList.isEmpty())
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG. Parsed" << rssiList.count() << "beacons from the RSSI record/Beacon list message";
                RESTRequest *request = new RESTRequest(m_restRequestTimeout);
                m_backend->postRSSIRecords(m_apID, rssiList, request);
                QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                request->timer.start();
                m_backendRequests.append(request);
            }
            else
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING. Could not parse any data from the RSSI record/Beacon list message";
            }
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
                /// Calculate the amount of location data "rows"
                locationCount = ((aofData.length() - 6) / 4);
                /// Compare it to the location count in the message
                if(locationCount != ((quint8)aofData.data()[3] & 0xF0) >> 4)
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Location count value was different than the actual amount of location data in the location AoF message.";
                }
                float voltage        = (quint8)aofData.data()[4] * m_tagVoltageBase;
                QVariantList locations;
                /// If there is any location data in the message, parse it
                if(locationCount)
                {
                    /// Get the number of the "oldest" location data "row" where we will start the parsing
                    quint8 nextRow = ((quint8)aofData.data()[3] & 0x0F);
//                    if(latestLocationRow == 0) latestLocationRow = 6;
//                    else                       latestLocationRow -= 1;

                    /// Remove already parsed data and possible incomplete location data from the aofData QByteArray to make parsing the locationData easier
                    aofData = aofData.right(aofData.length() - 6);
                    aofData = aofData.left(locationCount * 4);

                    for(int i = 0; i < locationCount; i++)
                    {
                        /// Check if the latestLocationRow has overflown(-flowed?)
                        if(nextRow >= locationCount) nextRow = 0;

                        /// Parse data
                        QVariantMap tempMap;
                        quint8  areaNum   = (quint8)aofData.data()[nextRow * 4];
                        quint8  percent   = (quint8)aofData.data()[nextRow * 4+1];
                        QString beaconVID = aofData.mid(nextRow * 4+2, 2).toHex().toUpper();

                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG. Tag location" << i+1 << ":" << areaNum;

                        /// insert data to map
                        tempMap.insert("AreaNumber", areaNum);
                        tempMap.insert("Percent", percent);
                        tempMap.insert("BeaconId", beaconVID);
                        /// Insert map to list
                        locations << tempMap;

                        /// increment latestLocationRow
                        nextRow++;
                    }

//                    /// Extract the (possible) beacon data from the message
//                    for(int i = 6 + latestLocationRow * 4; i < aofData.length(); i+=4)
//                    {
//                        QVariantMap tempMap;
//                        quint8  areaNum   = (quint8)aofData.data()[i];
//                        quint8  percent   = (quint8)aofData.data()[i+1];
//                        QString beaconVID = aofData.mid(i+2, 2).toHex().toUpper();
//    //                    quint16 beaconVID = qFromBigEndian<quint16>((uchar*)(aofData.data() + i + 2));
//                        tempMap.insert("AreaNumber", areaNum);
//                        tempMap.insert("Percent", percent);
//    //                    tempMap.insert("BeaconId", QString::number(beaconVID, 16));
//                        tempMap.insert("BeaconId", beaconVID);
//                        locations << tempMap;
//                        locationCount--;
//    //                    qint8 rssi = aofData.data()[i+2];
//                    }
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG. Tag location data empty";
                }

                /// Send tag status to backend
                if(m_backendRequests.count() < m_maxBackendRequests)
                {
                    RESTRequest *request = new RESTRequest();
                    m_backend->putSCTag(id, rssi, voltage, m_apID, currentScreen, contentRevNo, QDateTime::currentMSecsSinceEpoch() / 1000, locations, request);
                    QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                    request->timer.start();
                    m_backendRequests.append(request);
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
                }
            }
            else
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING. Received Tag location AOF in wrong state.";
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
        }
        else if( ( ((MPipe_Agaidi_TXDone*)(&receivedMsg))->opCode()      == QueryAPI::Opcode_AoF
                && ((MPipe_Agaidi_TXDone*)(&receivedMsg))->commandData() == 0xA9 ))                      /// ATT

        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "TX Done ATT";
        }
        else if(((MPipe_Agaidi_TXDone*)(&receivedMsg))->opCode() == QueryAPI::Opcode_ApplicationShell
                && ((MPipe_Agaidi_TXDone*)(&receivedMsg))->commandData() == Client::UploadDataPort)     /// UploadContentMessage
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "TX Done UploadContent";
        }
    }
    /// Check if this was a ATT Request message
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_ATTRequest)
    {
        emit attRequestReceived();
    }
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_LogISF)
    {
        /// Check if this was a Beacon listen done message
        if( ((MPipe_Agaidi_LogISFFile*)&receivedMsg)->isfID() == 0xB0)   /// 0xB0 == List of received beacons
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Beacon data received";
            /// @todo Do something with the beacon data
            emit beaconDataReceived();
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
        ContentPacket *packet = new ContentPacket(content.toMap());
        /// Check if this packet is in the activeRevisions list
        /// @note This should probably be removed in the final product cause the received packets should always be in the active revisions list?
        /// @note If the backend does give us inactive packets on purpose, then we need to change the ContentList or the ContentPacket classes to somehow separate active/inactive packets
        if(!activeRevisions.contains(packet->packetRevisionNumber())) delete packet;
        else tempList.insert(packet->packetRevisionNumber(), packet);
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

void SC1_Core::setParameters(const QVariantMap &parameters)
{
    /// Set common parameters
    ControllerCore::setParameters(parameters);
    if(parameters.contains("MaxPacketsPerCycle"))
    {
        m_maxPacketsPerCycle = parameters.value("MaxPacketsPerCycle").toUInt();
    }
    else if(parameters.contains("ShoppingCartParameters"))  /// New way of passing the Controller specific parameters
    {
        if(parameters.value("ShoppingCartParameters").toMap().contains("MaxPacketsPerCycle"))
        {
            m_maxPacketsPerCycle = parameters.value("ShoppingCartParameters").toMap().value("MaxPacketsPerCycle").toUInt();

            /// @test Commented for testing purposes. Uncomment in final version!
//            m_backupTimer->start(); /// Restart timer
    //        this->saveControllerData();
        }
    }
}

//void SC1_Core::apActionDone(const QString &actionID, bool local)
//{
//    /// Check if this was an AP Firmware Action in which case we need to reboot
//    foreach(Action *a, m_apActions)
//    {
//        if(a->actionID() == actionID)
//        {

//        }
//    }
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
    /// Get the number of data "rows" and "OR" it to the packetCount variable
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
    bool retval = m_server->writeToISF(0xA9, 0, attData);
    if(!retval)
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING. Failed to write ATT.";
    }
    return retval;
}


bool SC1_Core::writeContentToSend(const QList<ContentPacket> &data)    /// @todo Add support for other shell command ports than data send! (Separate methods for those, most likely)
{
    /// @todo check shellDataToSRAM return values and do something with them
    for(int i = 0; i < data.count(); i++)
    {
        if(m_server->shellDataToSRAM(i, Client::UploadDataPort, Client::UploadDataPort, data.at(i).toByteArray()))
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Wrote shell data to SRAM, packet revision number" << data.at(i).packetRevisionNumber();
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Wrote shell data to SRAM, packet revision number" << data.at(i).packetRevisionNumber();
        }
    }
    return true;
}

QVariantMap SC1_Core::toMap() const
{
    QVariantMap map = ControllerCore::toMap();
//    map.insert("CoreType", "SC1");
    map.insert("ContentList", m_contentList.toMap());
    map.insert("MaxPacketsPerCycle", m_maxPacketsPerCycle);

    /// Parse the m_tempContentList monster
    QVariantList tempContent;
//    foreach(QPair<QList<quint16>, QMap<quint16, ContentPacket*> > dataPair, m_tempContentList)
    for(int i = 0; i < m_tempContentList.count(); i++)              /// iterate through all temp data pairs in the list
    {
        QVariantMap tempContentPair;
        QVariantList tempList;

        foreach(quint16 revnum, m_tempContentList.at(i).first)          /// iterate through all revision numbers in the the data pair
        {
            tempList.append(revnum);
        }
        tempContentPair.insert("ActiveContents", tempList);

        tempList.clear();
        foreach(ContentPacket *packet, m_tempContentList.at(i).second)   /// iterate through all content packets in the the data pair
        {
            tempList.append(packet->toMap());
        }
        tempContentPair.insert("ContentPackets", tempList);

        /// Append parsed content data pair into the QVariantList
        tempContent.append(tempContentPair);
    }

    map.insert("TempContentList", tempContent);

    return map;
}

void SC1_Core::resetContent()
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Resetting the AP contents!";
    m_outDatedDevicesList.clear();
    m_tempContentList.clear();
    m_contentList.clear();
    m_appStateMachine->reset();
    m_commStateMachine->reset();
}

void SC1_Core::saveControllerData() const
{
    /// @todo Wait until all running backend requests are done or they time out until writing data to disk?
    QVariantMap data;
    data.insert("BackendRESTConnection", m_backend->toMap());
    data.insert("SC1_Core", this->toMap());
    data.insert("ApplicationStateMachine", m_appStateMachine->toMap());
    QJson::Serializer ser;

    QFile file("controllerconf");
    if(!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to open controllerconf-file to save program data";
        return;
    }

    file.write(ser.serialize(data));
    file.close();
}




