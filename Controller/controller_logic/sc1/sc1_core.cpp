#include "sc1_core.h"

SC1_Core::SC1_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                   BackendRestConnection *backend, QString apID, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, apID, parent)
{
    /// Write UID to gateway
    int i = 0;
    while(i < 10 && !m_server->setUID(m_apId.toULongLong(0, 16)))
    {
        Client::SleeperThread::msleep(10);
        i++;
    }
    if(i >= 10)
    {
        logAPEvent(Client::ErrorEvent, "Could not write UID to the gateway during startup", "");
    }

//    m_server->setDefaultFrameConfig(0);
//    qDebug() << m_server->defaultFrameConfig();

//    /// Connect the newContentAdded signal so we can report the current latest revision to the backend
//    QObject::connect(&m_contentList, SIGNAL(newContentAdded()), this, SLOT(reportLatestRevision()));


    /// Try to read the ISFB files 0xA1 & 0xA2
    m_server->readFromISF(0xA1, 0, 0, m_A1Data);
    m_server->readFromISF(0xA2, 0, 0, m_A2Data);
    /// Check if we read ok data from the 0xA2 file
    if(m_A2Data.size() >= 2)
    {
        if(*((quint16*)m_A2Data.right(2).data()) == 0xFFFF) m_A2Data.clear();
    }

    /// Set the default communication channel in the Client layer
    m_comm->setChannelID(0x10);

    m_tagVoltageBase = 74.0 / 935.0;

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

    /// Connect the D7CommStateMachine watchdog timeout signal
    QObject::connect(m_commStateMachine, SIGNAL(commTimeout(int)), this, SLOT(commTimeout(int)));
    /// Connect the D7CommStateMachine report status signal
    QObject::connect(m_commStateMachine, SIGNAL(reportStatus()), this, SLOT(reportAPStatus()));

    /// Query the backend for new content
    RestRequest *request = new RestRequest(m_restRequestTimeout);
    m_backend->getContent(m_apId, m_contentList.latestRevision() + 1, request);
    QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
    request->timer.start();
    m_backendRequests.append(request);
}

SC1_Core::SC1_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                   BackendRestConnection *backend, const QVariantMap &data, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, data.value("SC1_Core").toMap(), parent),
    m_contentList(data.value("SC1_Core").toMap().value("ContentList").toMap())
{
    QVariantMap coreData = data.value("SC1_Core").toMap();
    m_tagVoltageBase = 74.0 / 935.0;

    /// Write UID to gateway
    int i = 0;
    while(i < 10 && !m_server->setUID(m_apId.toULongLong(0, 16)))
    {
        Client::SleeperThread::msleep(10);
        i++;
    }
    if(i >= 10)
    {
        logAPEvent(Client::ErrorEvent, "Could not write UID to the gateway during startup", "");
    }

    /// Set the default communication channel in the Client layer
    m_comm->setChannelID(0x10);

    /// Reset Sync & ATT
    this->writeSync(false, false, 0);
    this->writeATT(0, 0, 0xFF);

//    /// Connect the newContentAdded signal so we can report the current latest revision to the backend
//    QObject::connect(&m_contentList, SIGNAL(newContentAdded()), this, SLOT(reportLatestRevision()));

    if(coreData.contains("MaxPacketsPerCycle"))
    {
        m_maxPacketsPerCycle = coreData.value("MaxPacketsPerCycle").toUInt();
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: \"MaxPacketsPerCycle\" parameter not found in the parameter file, using default value";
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

    if(coreData.contains("A1Data"))
    {
        m_A1Data = coreData.value("A1Data").toByteArray();
    }
    else
    {
        /// Try to read data from the gateway itself
        m_server->readFromISF(0xA1, 0, 0, m_A1Data);
    }

    if(coreData.contains("A2Data"))
    {
        m_A2Data = coreData.value("A2Data").toByteArray();
    }
    else
    {
        /// Try to read data from the gateway itself
        m_server->readFromISF(0xA2, 0, 0, m_A2Data);
        /// Check if we read ok data from the 0xA2 file
        if(m_A2Data.size() >= 2)
        {
            if(*((quint16*)m_A2Data.right(2).data()) == 0xFFFF) m_A2Data.clear();
        }
    }

    /// newActions must be called here instead of the base class constructor because newActions is pure virtual in the base class
    /// and since this class isn't constructed yet it can't call this class' newActions
    this->newActions(coreData.value("APActions"));

    m_appStateMachine  = new ApplicationStateMachine(this);
    m_commStateMachine = new DASH7CommunicationStateMachine(this);

    /// Connect the D7CommStateMachine watchdog timeout signal
    QObject::connect(m_commStateMachine, SIGNAL(commTimeout(int)), this, SLOT(commTimeout(int)));
    /// Connect the D7CommStateMachine report status signal
    QObject::connect(m_commStateMachine, SIGNAL(reportStatus()), this, SLOT(reportAPStatus()));

    m_appStateMachine->setup(&m_contentList, m_commStateMachine, &m_tempContentList, data.value("ApplicationStateMachine").toMap());
    m_commStateMachine->setup(m_appStateMachine, &m_outDatedDevicesList, &m_contentList);

    m_appStateMachine->start();
    m_commStateMachine->start();

    if(coreData.contains("StatusReportFrequency"))
    {
        m_commStateMachine->setStatusReportFrequency(coreData.value("StatusReportFrequency").toInt());
    }
//    else
//    {
//        m_commStateMachine->setStatusReportFrequency(600);
//    }

    /// Report current revision number to backend (?)
    reportLatestRevision();

    /// Query the backend for new content
    RestRequest *request = new RestRequest(m_restRequestTimeout);
    m_backend->getContent(m_apId, m_contentList.latestRevision() + 1, request);
    QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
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
            RestRequest *request = NULL;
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
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Could not find a RESTRequest object for the received REST response";
                return;
            }

            /// Check the request type and handle the response accordingly
            /// @note Failed requests are not handled here, they are handled in the request timeout handler.
            ///       Therefore we only stop the request timer if the request is successful (or if we don't want to retry it).
            switch(request->requestType)
            {

                case BackendRestConnection::PutSCTag:
                if(ok)
                {
                    request->timer.stop();
                    m_backendRequests.removeAll(request);
                    delete request;
                }
                break;

                case BackendRestConnection::PutAPRevision:
                if(ok)
                {
                    request->timer.stop();
                    m_backendRequests.removeAll(request);
                    delete request;
                }
                break;

                case BackendRestConnection::GetContent:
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
                        RestRequest *newreq = new RestRequest();
                        /// The Action's ID is stored in the request parameters
                        m_backend->deleteAction(m_apId, request->parameters.at(2).toString(), newreq);
                        QObject::connect(newreq, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                        newreq->timer.start();
                        m_backendRequests.append(newreq);
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
                    }
    //                }
                    this->newContent(responseData);
                    delete request;
                }
                break;

                case BackendRestConnection::PostRSSIRecords:
                if(ok)
                {
                    request->timer.stop();
                    m_backendRequests.removeAll(request);
                    delete request;
                }
                break;

                case BackendRestConnection::PutSCAPStatus:
                    request->timer.stop();
                    m_backendRequests.removeAll(request);
                    delete request;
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

//void SC1_Core::apActionDone(const QString &actionID, bool local)
//{
//    Action *action = NULL;
//    if(m_pendingAction != NULL && m_pendingAction->actionID() == actionID) action = m_pendingAction;
//    else
//    {
//        foreach(Action* a, m_apActions)
//        {
//            if(a->actionID() == actionID)
//            {
//                action = m_pendingAction;
//                break;
//            }
//        }
//    }

//    if(action == NULL)
//    {
//        /// Action not found in m_apActions, ignore(?)
//        return;
//    }

//    /// Check if the Action was a CC430 FirmwareAction, if it was then we need to rewrite the sync
//    if(action->type() == Action::APFirmwareActionType)
//    {
//        if(((APFirmwareAction*)action)->firmwareType() == "Cc430")
//        {
//            /// Rewrite the sync data
//            if(m_commStateMachine->beaconListenBitState())
//            {
//                m_commStateMachine->requestBeaconListenOn();
//            }
//            else
//            {
//                m_commStateMachine->requestBeaconListenOff();
//            }

//            if(m_commStateMachine->tagListenBitState())
//            {
//                m_commStateMachine->requestTagListenOn();
//            }
//            else
//            {
//                m_commStateMachine->requestTagListenOff();
//            }
//        }
//    }
//    else
//    {
//        /// Call base class method
//        ControllerCore::apActionDone(actionID, local);
//    }
//}

void SC1_Core::beaconActionDone(const QString &actionID, bool local)
{
    /// Local Actions should be deleted immediately
    if(local)
    {
        this->removeDoneBeaconAction(actionID);
    }
    else
    {
        this->actionDone(actionID);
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
        /// @todo Backend: In AP Actions "TargetDeviceID" should be same as "AccessPoint"! (Or should they?)
//        if(targetID.toULongLong(NULL, 16) == m_apID)
        if(a.toMap().value("AccessPoint").toString() == m_apId)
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
//                if(m_backendRequests.count() < m_maxBackendRequests)
//                {
                    /// Update m_latestActionID
                    /// @todo HANDLE INT OVERFLOW!
                    if(a.toMap().value("ActionSerialNumber").toString().toULongLong() >= m_latestActionID + 1)
                    {
                        m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
                    }

                    /// We don't have a separate Action class for the GetContentAction, instead we just query the backend for the content here and now
                    /// The Action is deleted from the backend in the response handler!
                    RestRequest *request = new RestRequest();
                    m_backend->getContent(m_apId, m_contentList.latestRevision() + 1, request);
                    /// Add the Action ID to the request parameters as well so we can delete the Action in the response Handler
                    request->parameters.append(a.toMap().value("ActionSerialNumber").toString());
                    QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                    request->timer.start();
                    m_backendRequests.append(request);
//                }
            }
            else if(a.toMap().value("ActionType").toInt() == Action::GetAPParametersActionType)
            {
//                if(m_backendRequests.count() < m_maxBackendRequests)
//                {
                    /// Update m_latestActionID
                    /// @todo HANDLE INT OVERFLOW!
                    if(a.toMap().value("ActionSerialNumber").toString().toULongLong() >= m_latestActionID + 1)
                    {
                        m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
                    }

                    /// The GetAPParametersAction is handled similarly to the GetContentAction
                    RestRequest *request = new RestRequest();
                    m_backend->getAPParameters(m_apId, request);
                    /// Add the Action ID to the request parameters as well so we can delete the Action in the response Handler
                    request->parameters.append(a.toMap().value("ActionSerialNumber").toString());
                    QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                    request->timer.start();
                    m_backendRequests.append(request);
//                }
            }
            else if(a.toMap().value("ActionType").toInt() == Action::APFirmwareActionType)
            {
                /// Update m_latestActionID
                /// @todo HANDLE INT OVERFLOW!
                if(a.toMap().value("ActionSerialNumber").toString().toULongLong() >= m_latestActionID + 1)
                {
                    m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
                }

                Action *action = new APFirmwareAction(a.toMap());
                /// Set interface objects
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
                if(a.toMap().value("ActionSerialNumber").toString().toULongLong() >= m_latestActionID + 1)
                {
                    m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
                }

                Action *action = new ISFBAction(a.toMap());
                action->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display, m_server);
                QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(apActionDone(QString,bool)));
                QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(apActionFailed(QString,bool,QString,QString)));
                m_apActions.append(action);

                /// If this was a write ISFB 0xA1 or 0xA2 Action, then we need to store the data
                if(a.toMap().value("FileId").toInt() == 0xA1)
                {
                    m_A1Data.clear();
                    foreach (QVariant var, a.toMap().value("Payload").toList())
                    {
                        m_A1Data.append(var.toUInt());
                    }
                }
                else if(a.toMap().value("FileId").toInt() == 0xA2)
                {
                    m_A2Data.clear();
                    foreach (QVariant var, a.toMap().value("Payload").toList())
                    {
                        m_A2Data.append(var.toUInt());
                    }
                }
            }
            else if(a.toMap().value("ActionType").toInt() == Action::ResetAPContentActionType)
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ResetAPContentAction received from backend";
                /// Update m_latestActionID
                /// @todo HANDLE INT OVERFLOW!
                if(a.toMap().value("ActionSerialNumber").toString().toULongLong() >= m_latestActionID + 1)
                {
                    m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
                }

                /// Reset the content here and delete the Action immediately
                this->resetContent();
                this->actionDone(a.toMap().value("ActionSerialNumber").toString());
            }
            else if(a.toMap().value("ActionType").toInt() == Action::ResetBeaconActionType)
            {
                /// Update m_latestActionID
                /// @todo HANDLE INT OVERFLOW!
                if(a.toMap().value("ActionSerialNumber").toString().toULongLong() >= m_latestActionID + 1)
                {
                    m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
                }

                Action *action = new ResetBeaconAction(a.toMap());
                /// Set interface objects
                action->setInterfaceObjects(m_comm, NULL, NULL, NULL, NULL);
                /// Connect signals
                QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(beaconActionDone(QString,bool)));
                QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(beaconActionFailed(QString,bool,QString,QString)));
                m_beaconActionList.append(action);
                m_commStateMachine->requestBeaconListenOn();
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

void SC1_Core::actionHandler()
{
    /// Check if there is already a running Action
    if(m_pendingAction == NULL)
    {
        foreach (Action *a, m_apActions)
        {
            /// Get the next undone action
            if(!a->isDone())
            {
                /// If the Action is a FirmwareAction we need to stop the D7CommStateMachine watchdog and read the files 0xA1 & 0xA2 so we can rewrite them after the reprogramming
                if(a->type() == Action::APFirmwareActionType)
                {
                    if(((APFirmwareAction*)a)->firmwareType() == "Cc430")
                    {
                        m_commStateMachine->stopWatchdog();
                        ISFBAction *action;/*, *action2;*/
//                        QByteArray fileData;
                        int i = 0;
                        /// Check if there is stored data, if not then try to read the current data
                        if(m_A2Data.isEmpty())
                        {
                            while(!m_server->readFromISF(0xA2, 0, 0, m_A2Data) && ++i < 5)
                            {
    //                            Client::SleeperThread
                            }
                        }
                        /// Check if we have ok data for the 0xA2 file
                        if(m_A2Data.size() >= 2)
                        {
                            if((*((quint16*)m_A2Data.right(2).data()) == 0xFFFF)) m_A2Data.clear();
                        }
                        if(i < 5 && !m_A2Data.isEmpty())
                        {
                            action = new ISFBAction(true, m_apId, "-1", m_apId, 0xA2, m_A2Data, 1);
                            action->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display, m_server);
                            QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(apActionDone(QString,bool)));
                            QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(apActionFailed(QString,bool,QString,QString)));

                            m_apActions.append(action);
//                            m_apActions.append(action2);
//                            fileData.clear();
                        }
                        else
                        {
                            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Failed to read ISFB file 0xA2";
//                            /// Skip the Action(?)
//                            delete action1;
//                            continue;
                        }

                        i = 0;

                        /// Check if there is stored data, if not then try to read the current data
                        if(m_A1Data.isEmpty())
                        {
                            while(!m_server->readFromISF(0xA1, 0, 0, m_A1Data) && ++i < 5)
                            {
        //                            Client::SleeperThread
                            }
                        }
                        if(i < 5 && !m_A1Data.isEmpty())
                        {
                            action = new ISFBAction(true, m_apId, "-1", m_apId, 0xA1, m_A1Data, 1);
                            action->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display, m_server);
                            QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(apActionDone(QString,bool)));
                            QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(apActionFailed(QString,bool,QString,QString)));

                            m_apActions.append(action);
//                            fileData.clear();
                        }
                        else
                        {
                            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Failed to read ISFB file 0xA1";
//                            /// Skip the Action(?)
//                            continue;
                        }
                    }
                }
                m_pendingAction = a;
                a->run();
                return;
            }
        }
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "There already was a pending action, exiting actionHandler";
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

        const MPipe_AnnouncementOfFile *aof = static_cast<const MPipe_AnnouncementOfFile *>(&receivedMsg);
        /// Get sender id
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
                qint8 rssiValue;
                bvid = aofData.mid(i, 2).toHex().toUpper();
                rssiValue = aofData.data()[i+7];
                rssiRecord.insert("DeviceId", bvid);
                rssiRecord.insert("RssiValue", rssiValue);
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
                RestRequest *request = new RestRequest(m_restRequestTimeout);
                m_backend->postRSSIRecords(m_apId, rssiList, request);
                QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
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
            /// Check if there is enough data in the message to parse from
            if(aofData.length() < 5)
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tag location AOF corrupted, not enough data to parse from.";
                return;
            }
            /// Get the tag's current content serial number from the message data
            quint16 contentRevNo = qFromBigEndian<quint16>((uchar*)aofData.data());

            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tag current revision:" << contentRevNo;

            /// Check states
            QSet<QAbstractState*> currentCommState = m_commStateMachine->m_commStateMachine->configuration();
            QSet<QAbstractState*> currentAppState  = m_appStateMachine->m_appStateMachine->configuration();
            if(currentCommState.contains(m_commStateMachine->m_aofReceiveState) && currentAppState.contains(m_appStateMachine->m_normalOperationState))
            {
                if(contentRevNo < m_contentList.latestRevision())
                {
                    QString vid = id.left(2) + id.right(2);
                    m_outDatedDevicesList.insertTag(vid, contentRevNo);

                    /// Update m_commStateMachine::m_revisionToSend if this is the lowest received rev num
                    int lowestRev = m_outDatedDevicesList.getLowestRevision();
                    if(lowestRev == -1 || contentRevNo <= lowestRev)
                    {
                        m_commStateMachine->m_revisionToSend = contentRevNo + 1;
                    }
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
            float voltage = (quint8)aofData.data()[4] * m_tagVoltageBase;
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
                    /// Check if the nextRow has overflown(-flowed?)
                    if(nextRow >= locationCount) nextRow = 0;

                    /// Parse data
                    QVariantMap tempMap;
                    quint8  areaNum   = (quint8)aofData.data()[nextRow * 4];
                    quint8  percent   = (quint8)aofData.data()[nextRow * 4+1];
                    quint8 onLocation = (percent & (quint8)0x80) >> 7;
                    percent = percent & (quint8)0x7F;
                    QString beaconVID = aofData.mid(nextRow * 4+2, 2).toHex().toUpper();

                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG. Tag location" << i+1 << ":" << areaNum << " onLocation:" << onLocation;

                    /// insert data to map
                    tempMap.insert("AreaNumber", areaNum);
                    tempMap.insert("Percent", percent);
                    tempMap.insert("OnLocation", onLocation);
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
                RestRequest *request = new RestRequest();
                m_backend->putSCTag(id, rssi, voltage, m_apId, currentScreen, contentRevNo, QDateTime::currentMSecsSinceEpoch() / 1000, locations, request);
                QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                request->timer.start();
                m_backendRequests.append(request);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
//            else
//            {
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING. Received Tag location AOF in wrong state.";
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG. Current app state machine state(s)";
//                foreach(QAbstractState* state, currentAppState)
//                {
//                    qDebug() << state->objectName();
//                }
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG. Current comm state machine state(s)";
//                foreach(QAbstractState* state, currentCommState)
//                {
//                    qDebug() << state->objectName();
//                }
//            }
        }
        else if(fileID == 0x91) /// Beacon AoF
        {
            /// @todo parse data from the message and do stuff with it
            /// @obsolete We never get these directly. Instead the gateway collects them all and sends them all at once as a separate ALP msg (that is handled lower down in this same method)
        }
        else if(fileID == 0xA9) /// ATT
        {
            /// Check if this id was not the id of this AP (should never be in normal situations)
            if(id.length() == 2 && Q_UNLIKELY(id == this->vid()))
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: Received an ATT from an AP with the same VID! Ignoring.";
                return;
            }
            else if(Q_UNLIKELY(id.length() == 8) && Q_UNLIKELY(id == m_apId))   ///< This is even more unlikely than the above, because ATT's are not sent with UID (actually none of the messages in the SC case are)
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: Received an ATT from an AP with the same UID! Ignoring.";
                return;
            }
            /// Store data to the rssi list
            m_apRSSIList.insert(id, qMakePair(rssi, QDateTime::currentMSecsSinceEpoch() / 1000));
        }
    }
    /// Check if this was a TX Done message
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_TXDone)
    {
        /// @todo Create an enum for all the different Agaidi ISF files
        if(   static_cast<const MPipe_Agaidi_TXDone *>(&receivedMsg)->opCode() == QueryAPI::Opcode_AoF
           && static_cast<const MPipe_Agaidi_TXDone *>(&receivedMsg)->commandData() == 0xA0)     /// Sync message
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "TX Done Sync";
            emit syncSent();
        }
        else if(   static_cast<const MPipe_Agaidi_TXDone *>(&receivedMsg)->opCode() == QueryAPI::Opcode_AoF
                && static_cast<const MPipe_Agaidi_TXDone *>(&receivedMsg)->commandData() == 0xA9 )                      /// ATT

        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "TX Done ATT";
        }
        else if(   static_cast<const MPipe_Agaidi_TXDone *>(&receivedMsg)->opCode() == QueryAPI::Opcode_ApplicationShell
                && static_cast<const MPipe_Agaidi_TXDone *>(&receivedMsg)->commandData() == Client::UploadDataPort)     /// UploadContentMessage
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
        if(static_cast<const MPipe_Agaidi_LogISFFile *>(&receivedMsg)->isfID() == 0xB0)   /// 0xB0 == List of received beacons
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Beacon data received";
            /// The parsing of this data is now useless according to Antti(?)
            /// Beacon RSSI values are now parsed from the handshake message
//            QByteArray beaconList = receivedMsg.payload();
//            /// Parse the beacon list
//            for(int i = 0; i + 7 < receivedMsg.payload().length(); i+=8)
//            {
//                QString beaconVID = beaconList.mid(i*8, 2).toHex().toUpper();
//                if(beaconVID == "FFFF") break;  /// Get out of the loop

//                /// The VID of the AP with the strongest RSSI value
//                QString apVID = beaconList.mid(i*8+2, 2).toHex().toUpper();
//                if(apVID == "FFFF") break;  /// Get out of the loop

//                /// The RSSI value of the above AP
//                quint8 strongestAPRSSI = (quint8)beaconList.data()[i*8+4];
//                if(strongestAPRSSI == 0xFF) break;  /// Get out of the loop

////                if((quint8)beaconList.data()[i*8+5] == 0xFF) break;  /// Get out of the loop
////                if((quint8)beaconList.data()[i*8+6] == 0xFF) break;  /// Get out of the loop

//                /// The RSSI value from the beacon to this AP
//                quint8 rssi = (quint8)beaconList.data()[i*8+7];
//                if(rssi == 0xFF) break;  /// Get out of the loop

////                /// insert data to map
////                tempMap.insert("BeaconVID", beaconVID);
////                tempMap.insert("APVID", apVID);
////                tempMap.insert("APRSSI", strongestAPRSSI);
////                tempMap.insert("RSSI", rssi);
////                /// Insert map to list
////                locations << tempMap;
//            }

            /// Inform interested parties that the beacon list message has been received from the gateway
            emit beaconDataReceived();

            /// Run a Beacon Action if the beacon listen bit is on and if there are any Beacon Actions
            if(m_commStateMachine->beaconListenBitState())
            {
                bool undoneActions = true;
                /// Check if there are any undone Actions
                foreach (Action *a, m_beaconActionList)
                {
                    /// Get the next undone action
                    if(!a->isDone())
                    {
                        undoneActions = false;
//                        QString id = a->actionID();
                        a->run();
                        break;
//                        emit beaconActionDone(id);
                    }
                }

                if(undoneActions)
                {
                    /// There were no undone Beacon Actions. Clear the beacon listen bit.
                    m_commStateMachine->requestBeaconListenOff();
                }
            }
        }
    }
    else if(receivedMsg.DirectiveID() == ALP::DirID_Response && receivedMsg.DirectiveCMD() == ALP::DirCMD_ShellCommandResponse)
    {
        /// Get sender id
        QString id = static_cast<const MPipe_Response_ShellCommand *>(&receivedMsg)->getSenderID();
        /// Get rssi
        qint8 rssi = static_cast<const MPipe_Response_ShellCommand *>(&receivedMsg)->getRSSI();
        quint8 sPort = 0, dPort = 0;
        QByteArray data;
        static_cast<const MPipe_Response_ShellCommand *>(&receivedMsg)->getShellResponseData(sPort, dPort, data);
        /// Beacon handshake
        if(sPort == 0x30 && dPort == 0x30)
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "A beacon handshake received from beacon:" << id;
            /// Store data to the rssi list
            m_beaconRSSIList.insert(id, qMakePair(rssi, QDateTime::currentMSecsSinceEpoch() / 1000));
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "A shell command response received. Source port:" << sPort << " Destination port:" << dPort
                 << " Raw data:" << data.toHex();
        }
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Message received from DASH7Client interface. DirID:" << QString::number(receivedMsg.DirectiveID(), 16)
                 << " DirCMD:" << QString::number(receivedMsg.DirectiveCMD(), 16);
    }
}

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
    foreach(QVariant contentPacket, contents)
    {
//        ContentPacket *packet = new ContentPacket(content.toMap());

        /// Check if this packet is in the activeRevisions list
        /// @note This should probably be removed in the final product cause the received packets should always be in the active revisions list?
        /// @note If the backend does give us inactive packets on purpose, then we need to change the ContentList or the ContentPacket classes to somehow separate active/inactive packets
//        if(!activeRevisions.contains(packet->packetRevisionNumber())) delete packet;
//        else tempList.insert(packet->packetRevisionNumber(), packet);
        if(activeRevisions.contains(contentPacket.toMap().value("PacketRevisionNumber").toUInt()))
        {
            ContentPacket *packet = new ContentPacket(contentPacket.toMap());
            tempList.insert(packet->packetRevisionNumber(), packet);
        }
    }

    bool retval = false;
    /// Check if we can add the new content to the ContentList or not
    QSet<QAbstractState*> currentAppState = m_appStateMachine->m_appStateMachine->configuration();
    if(currentAppState.contains(m_appStateMachine->m_normalOperationState))
    {
        if(m_tempContentList.isEmpty())
        {
            m_contentList.deleteObsoleteContent(activeRevisions);
            m_contentList.addContent(tempList);
            retval = true;
        }
        else
        {
            /// We shouldn't get in this branch normally, but because bugs we have to do this
            /// Add the just received data to the back of the m_tempContentList and the take the first Data Pair from the m_tempContentList and insert them to the m_contentList
            QPair<QList<quint16>, QMap<quint16, ContentPacket*> > tempPair;
            tempPair.first = activeRevisions;
            tempPair.second = tempList;
            m_tempContentList.append(tempPair);
            do  /// Do this until addContent returns true or m_tempContentList is empty
            {
                tempPair = m_tempContentList.takeFirst();
                m_contentList.deleteObsoleteContent(tempPair.first);
                retval = m_contentList.addContent(tempPair.second);
            } while(!retval && !m_tempContentList.isEmpty());
        }
    }
    else
    {
//        if(!m_tempContentList.isEmpty())
//        {
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "New content wasn't added to contentlist, tempContentList was not empty";
//        }

        if(!currentAppState.contains(m_appStateMachine->m_normalOperationState))
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "New content wasn't added to contentlist, current AppStateMachine state:" << (*currentAppState.begin())->objectName();
        }
        /// Add content to temp list QPair object that contains both the active revisions list and the content list
        QPair<QList<quint16>, QMap<quint16, ContentPacket*> > tempPair;
        tempPair.first = activeRevisions;
        tempPair.second = tempList;
        m_tempContentList.append(tempPair);
        retval = false;
    }
    /// Report the latest revision number to the backend
    reportLatestRevision();
    return retval;
}

bool SC1_Core::setParameters(const QVariantMap &parameters)
{
    /// Set common parameters
    bool settingsChanged = ControllerCore::setParameters(parameters);
    if(parameters.contains("ShoppingCartParameters"))  /// New way of passing the Controller specific parameters
    {
        if(parameters.value("ShoppingCartParameters").toMap().contains("MaxPacketsPerCycle"))
        {
            m_maxPacketsPerCycle = parameters.value("ShoppingCartParameters").toMap().value("MaxPacketsPerCycle").toUInt();
            settingsChanged = true;
        }
        if(parameters.value("ShoppingCartParameters").toMap().contains("MaxContentTransmissionCycles"))
        {
            m_appStateMachine->setMaxContentTransmissionCycles(parameters.value("ShoppingCartParameters").toMap().value("MaxContentTransmissionCycles").toUInt());
            settingsChanged = true;
        }
        if(parameters.value("ShoppingCartParameters").toMap().contains("StatusReportFrequency"))
        {
            m_commStateMachine->setStatusReportFrequency(parameters.value("ShoppingCartParameters").toMap().value("StatusReportFrequency").toInt());
            settingsChanged = true;
        }
    }
    if(settingsChanged)
    {
        m_backupTimer->start(); /// Restart timer
        this->saveControllerData();
    }

    return settingsChanged;
}

bool SC1_Core::writeSync(bool tagListen, bool beaconListen, quint16 revision)
{
    QByteArray temp;
    if(tagListen && beaconListen)
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG. Writing sync. Beacon & Tag listen bits on. Revision" << revision;
        temp.append(char(0x80 + 0x40));  /// flags, "beacon listen" & "tag listen"-bits on
    }
    else if(tagListen)
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG. Writing sync. Beacon listen off Tag listen on. Revision" << revision;
        temp.append(char(0x40));  /// flags, "tag listen"-bit on & "beacon listen"-bit off
    }
    else if(beaconListen)
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG. Writing sync. Beacon listen on Tag listen off. Revision" << revision;
        temp.append(char(0x80));  /// flags, "beacon listen"-bit on & "tag listen"-bit off
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG. Writing sync. Beacon & Tag listen bits off. Revision" << revision;
        temp.append(char(0));  /// flags, "beacon listen" & "tag listen"-bits off
    }
    temp.append(*((quint8*)(&revision)+1));
    temp.append(*(quint8*)&revision);

    /// @test This if is for catching the mystical 0xFFFF sync revision problem
    if(revision == 0xFFFF)
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Writing revision 0xFFFF to sync msg";
        logAPEvent(Client::ErrorEvent, "ERROR. Writing revision 0xFFFF to sync msg", "");
//        while(true) Client::SleeperThread::sleep(6000);
    }

    if(m_server->writeToISF(0xA0, 3, temp))
    {
//        /// Test if the write was successtul
//        QByteArray tempp;
//        m_server->readFromISF(0xA0, 0, 6, tempp);
//        qDebug() << tempp;

        /// Write successful, send signal?
        emit syncWritten();
        return true;
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to write sync data!";
        return false;
    }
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
            attData.append(*((quint8*)(&tempData)+1));  /// Add the actual data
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
    for(int i = 0; i < data.count(); i++)
    {
        if(m_server->shellDataToSRAM(i, Client::UploadDataPort, Client::UploadDataPort, data.at(i).toByteArray()))
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Wrote shell data to SRAM slot" << i << ", packet revision number" << data.at(i).packetRevisionNumber();
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Failed to write shell data to SRAM slot" << i << ", packet revision number" << data.at(i).packetRevisionNumber();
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
    /// @todo We don't need to save this necessarily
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

    map.insert("StatusReportFrequency", m_commStateMachine->statusReportFrequency());

    if(!m_A1Data.isEmpty())
    {
        map.insert("A1Data", m_A1Data);
    }

    if(!m_A2Data.isEmpty())
    {
        map.insert("A2Data", m_A2Data);
    }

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
    /// We reset the Action ID & delete all Actions here also. We might need to make a separate Action for this in the future though
    m_pendingAction = NULL;
    while(!m_apActions.isEmpty())
    {
        delete m_apActions.takeFirst();
    }

    while(!m_beaconActionList.isEmpty())
    {
        delete m_beaconActionList.takeFirst();
    }

    m_latestActionID = Q_UINT64_C(0-1);

    m_apRSSIList.clear();
    m_beaconRSSIList.clear();

    /// Update current revision to backend
    reportLatestRevision();

    /// Save data to disk
    saveControllerData();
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



void SC1_Core::retryRequest(RestRequest *request)
{
    /// Check the request type and then redo it
    switch(request->requestType)
    {
        case BackendRestConnection::PutSCTag:
        {
            /// Check if the request is still running
            if(request->pending)
            {
                /// remove requestID dynamic property from the QNetworkReply object by setting an invalid QVariant
                /// requestID property is removed to stop BackendRestConnection from emitting the response signal in the request finished handler
                /// (plus some other reason(s)?)
                request->reply->setProperty("RequestID", QVariant());

                if(request->reply->isRunning())
                {
                    /// The request is running, abort it
                    request->reply->abort();
                }
            }

            RestRequest *test = 0;
            /// Remove the request from the m_backendRequests list
            for (int i = 0; i < m_backendRequests.length(); i++)
            {
                if(m_backendRequests.at(i)->requestID == request->requestID)
                {
                    /// Request found, jump out of the for loop
                    test = m_backendRequests.takeAt(i);
                    break;
                }
            }
            if(test == 0)
            {
                qDebug() << "ERROR. Could not find the REST request that timed out in the m_backendRequests list!";
            }

//            if(m_backendRequests.count() < m_maxBackendRequests)
//            {
                RestRequest *newreq = new RestRequest(m_restRequestTimeout);
                m_backend->putSCTag(request->parameters.at(0).toString(), request->parameters.at(1).toInt(), request->parameters.at(2).toFloat(),
                                    request->parameters.at(3).toString(), request->parameters.at(4).toUInt(), request->parameters.at(5).toUInt(),
                                    request->parameters.at(6).toLongLong(), request->parameters.at(7).toList(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
//            }
        }
        break;



        case BackendRestConnection::GetContent:
        {
            /// Check if the request is still running
            if(request->pending)
            {
                /// remove requestID dynamic property from the QNetworkReply object by setting an invalid QVariant
                /// requestID property is removed to stop BackendRestConnection from emitting the response signal in the request finished handler
                /// (plus some other reason(s)?)
                request->reply->setProperty("RequestID", QVariant());

                if(request->reply->isRunning())
                {
                    /// The request is running, abort it
                    request->reply->abort();
                }
            }

            RestRequest *test = 0;
            /// Remove the request from the m_backendRequests list
            for (int i = 0; i < m_backendRequests.length(); i++)
            {
                if(m_backendRequests.at(i)->requestID == request->requestID)
                {
                    /// Request found, jump out of the for loop
                    test = m_backendRequests.takeAt(i);
                    break;
                }
            }
            if(test == 0)
            {
                qDebug() << "ERROR. Could not find the REST request that timed out in the m_backendRequests list!";
            }

            /// @note This request is always(?) made by/because of an Action, should we handle the retrying somehow differently?
            RestRequest *newreq = new RestRequest(m_restRequestTimeout);
            m_backend->getContent(request->parameters.at(0).toString(), m_contentList.latestRevision() + 1 /*request->parameters.at(1).toUInt()*/, newreq);
            /// If there is an Action ID in the request parameters add it to the new request parameters as well so we can delete the Action in the response Handler
            if(request->parameters.count() >= 3)
            {
                newreq->parameters.append(request->parameters.at(2).toString());
            }
            QObject::connect(newreq, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
            newreq->timer.start();
            m_backendRequests.append(newreq);
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
        }
        break;

        case BackendRestConnection::PutAPRevision:
        {
            /// Check if the request is still running
            if(request->pending)
            {
                /// remove requestID dynamic property from the QNetworkReply object by setting an invalid QVariant
                /// requestID property is removed to stop BackendRestConnection from emitting the response signal in the request finished handler
                /// (plus some other reason(s)?)
                request->reply->setProperty("RequestID", QVariant());

                if(request->reply->isRunning())
                {
                    /// The request is running, abort it
                    request->reply->abort();
                }
            }

            RestRequest *test = 0;
            /// Remove the request from the m_backendRequests list
            for (int i = 0; i < m_backendRequests.length(); i++)
            {
                if(m_backendRequests.at(i)->requestID == request->requestID)
                {
                    /// Request found, jump out of the for loop
                    test = m_backendRequests.takeAt(i);
                    break;
                }
            }
            if(test == 0)
            {
                qDebug() << "ERROR. Could not find the REST request that timed out in the m_backendRequests list!";
            }

            RestRequest *newreq = new RestRequest(m_restRequestTimeout);
            m_backend->putAPRevision(request->parameters.at(0).toString(), m_contentList.latestRevision()/*request->parameters.at(1).toUInt()*/, newreq);
            QObject::connect(newreq, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
            newreq->timer.start();
            m_backendRequests.append(newreq);
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
        }
        break;

        case BackendRestConnection::PutSCAPStatus:
        {
            /// Just call the reportAPStatus method, it will automatically delete all PutSCAPStatus requests and make a new one
            reportAPStatus();
            return;
//            /// Check if the request is still running
//            if(request->pending)
//            {
//                /// remove requestID dynamic property from the QNetworkReply object by setting an invalid QVariant
//                /// requestID property is removed to stop BackendRestConnection from emitting the response signal in the request finished handler
//                /// (plus some other reason(s)?)
//                request->reply->setProperty("RequestID", QVariant());

//                if(request->reply->isRunning())
//                {
//                    /// The request is running, abort it
//                    request->reply->abort();
//                }
//            }

//            RESTRequest *test = 0;
//            /// Remove the request from the m_backendRequests list
//            for (int i = 0; i < m_backendRequests.length(); i++)
//            {
//                if(m_backendRequests.at(i)->requestID == request->requestID)
//                {
//                    /// Request found, jump out of the for loop
//                    test = m_backendRequests.takeAt(i);
//                    break;
//                }
//            }
//            if(test == 0)
//            {
//                qDebug() << "ERROR. Could not find the REST request that timed out in the m_backendRequests list!";
//            }

//            RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
//            m_backend->putSCAPStatus(request->parameters.at(0).toString(), request->parameters.at(1).toList(), request->parameters.at(2).toList(), m_contentList.latestRevision(), newreq);
//    //        m_backend->putAPRevision(request->parameters.at(0).toString(), m_contentList.latestRevision()/*request->parameters.at(1).toUInt()*/, newreq);
//            QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
//            newreq->timer.start();
//            m_backendRequests.append(newreq);
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
        }
        break;

        default:
        /// This request is not meant to be restarted here, call base class method
        ControllerCore::retryRequest(request);
        /// return here because the request object was deleted in the base class method and we don't want to do it again!
        return;
        break;
    }

    /// Delete the old request object
    delete request;
}

void SC1_Core::commTimeout(int timeoutCount)
{
    if(timeoutCount == 1)
    {
        QSet<QAbstractState*> currentCommState = m_commStateMachine->m_commStateMachine->configuration();
        logAPEvent(Client::ErrorEvent, "Resetting the CC430", "No communication messages received from the MPipe for 20 seconds. Current D7CommStateMachine state " + (*currentCommState.begin())->objectName());
        m_client->reset();
    }
    else if(timeoutCount == 2)
    {
        QSet<QAbstractState*> currentCommState = m_commStateMachine->m_commStateMachine->configuration();
        logAPEvent(Client::ErrorEvent, "Reprogramming the CC430", "CC430 unresponsive even after reset. Current D7CommStateMachine state " + (*currentCommState.begin())->objectName());

        ISFBAction *action;
//        QByteArray fileData;
        int i = 0;

        /// Check if there is stored data, if not then try to read the current data
        if(m_A1Data.isEmpty())
        {
            while(!m_server->readFromISF(0xA1, 0, 0, m_A1Data) && ++i < 5)
            {
    //                            Client::SleeperThread
            }
        }
        /// Check if we have ok data for the 0xA2 file
        if(m_A1Data.size() >= 2)
        {
            if(*((quint16*)m_A2Data.right(2).data()) == 0xFFFF) m_A1Data.clear();
        }
        if(i < 5 && !m_A1Data.isEmpty())
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: ISFB file 0xA1 read successfully";
            action = new ISFBAction(true, m_apId, "-1", m_apId, 0xA1, m_A1Data, 1);
            action->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display, m_server);
            QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(apActionDone(QString,bool)));
            QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(apActionFailed(QString,bool,QString,QString)));

            m_apActions.append(action);
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Failed to read ISFB file 0xA1";
        }

        i = 0;

        /// Check if there is stored data, if not then try to read the current data
        if(m_A2Data.isEmpty())
        {
            while(!m_server->readFromISF(0xA2, 0, 0, m_A2Data) && ++i < 5)
            {
    //          Client::SleeperThread
            }
        }
        if(i < 5 && !m_A2Data.isEmpty())
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: ISFB file 0xA2 read successfully";
            action = new ISFBAction(true, m_apId, "-1", m_apId, 0xA2, m_A2Data, 1);
            action->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display, m_server);
            QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(apActionDone(QString,bool)));
            QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(apActionFailed(QString,bool,QString,QString)));

            m_apActions.append(action);
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Failed to read ISFB file 0xA2";
        }

        /// Reprogram the CC430
        m_client->closeSerialport();
        QString arguments = "./CC430Programmer -f CC430FW -s ";
#ifdef Q_WS_QWS

#if CONTROLLER_LOGIC == CL_P2D
        arguments.append("/dev/ttySP1 -e");
#else
        arguments.append("/dev/ttyO0 -e");
#endif

#else
        arguments.append("/dev/ttyUSB0 -d");
#endif
        QProcess *programmer = new QProcess();
        int retval = 0;
        i = 0;
        QProcess::ExitStatus status = QProcess::NormalExit;
        do
        {
            programmer->start(arguments);
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware reprogramming started";
            /// @todo make the updating asynchronous by connecting QProcess finished to a new APFirmwareAction callback and then checking the exitcode there!
            if(!programmer->waitForFinished(100000))
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware reprogramming timed out, retrying";
                /// Programmer hanged, call terminate
                programmer->terminate();
                if(!programmer->waitForFinished(5000))
                {
                    /// Still no response, call kill
                    programmer->kill();
                }
//                        retval == -1;
            }
            /// Check program output
            retval = programmer->exitCode();
            status = programmer->exitStatus();
        } while(((retval != 0) || (status != QProcess::NormalExit)) && (++i < 5));

        delete programmer;

        /// Check if the update was successful
        if(retval == 0 && status == QProcess::NormalExit)
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware reprogramming successful";
            logAPEvent(Client::ErrorEvent, "CC430 firmware reprogramming successful", "");
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware reprogramming failed";
            logAPEvent(Client::ErrorEvent, "FATAL ERROR. No firmware in CC430", "CC430 reprogramming failed");
        }
        /// Reconnect MPipe connection
        m_client->openSerialport();
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe connection opened";

        /// Wait for a while so the uC boots up
        /// @todo Wait for the "START" logger message that the uC sends after it has booted up
        Client::SleeperThread::msleep(4000);

        /// Restart watchdog
        m_commStateMachine->startWatchdog(60000);
    }
}

void SC1_Core::reportLatestRevision()
{
    /// Remove all pending similar requests
    /// @note This might be unsafe!
    RestRequest *request = 0;
    /// Remove the request from the m_backendRequests list
    for (int i = 0; i < m_backendRequests.length(); i++)
    {
        if(m_backendRequests.at(i)->requestType == BackendRestConnection::PutAPRevision)
        {
            /// Request found, take it out of the list
            request = m_backendRequests.takeAt(i);

            if(request->pending)
            {
                /// remove requestID dynamic property from the QNetworkReply object by setting an invalid QVariant
                /// requestID property is removed to stop BackendRestConnection from emitting the response signal in the request finished handler
                /// (plus some other reason(s)?)
                request->reply->setProperty("RequestID", QVariant());

                if(request->reply->isRunning())
                {
                    /// The request is running, abort it
                    request->reply->abort();
                }
            }
            request->timer.stop();
            delete request;
            /// Decrement the i because we took one item out of the list
            i--;
        }
    }

    /// Create a new request
    request = new RestRequest(m_restRequestTimeout);
    m_backend->putAPRevision(m_apId, m_contentList.latestRevision(), request);
    QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
    request->timer.start();
    m_backendRequests.append(request);
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
}

void SC1_Core::reportAPStatus()
{
    /// Remove all pending similar requests
    /// @note This might be unsafe!

    RestRequest *request = 0;
    /// Remove the request from the m_backendRequests list
    for (int i = 0; i < m_backendRequests.length(); i++)
    {
        if(m_backendRequests.at(i)->requestType == BackendRestConnection::PutSCAPStatus)
        {
            /// Request found, take it out of the list
            request = m_backendRequests.takeAt(i);

            if(request->pending)
            {
                /// remove requestID dynamic property from the QNetworkReply object by setting an invalid QVariant
                /// requestID property is removed to stop BackendRestConnection from emitting the response signal in the request finished handler
                /// (plus some other reason(s)?)
                request->reply->setProperty("RequestID", QVariant());

                if(request->reply->isRunning())
                {
                    /// The request is running, abort it
                    request->reply->abort();
                }
            }
            request->timer.stop();
            delete request;
            request = 0;
            /// Decrement the i because we took one item out of the list
            i--;
        }
    }

    QVariantList beacons;
    QVariantList aps;

    {
        QHash<QString, QPair<qint8, qint64> >::const_iterator i = m_beaconRSSIList.constBegin();
        while (i != m_beaconRSSIList.constEnd())
        {
            QVariantMap beacon;
            beacon.insert("BeaconId", i.key());
            beacon.insert("Rssi", i.value().first);
            beacon.insert("Timestamp", i.value().second);
            beacons.append(beacon);
            ++i;
        }
    }

    {
        QHash<QString, QPair<qint8, qint64> >::iterator i = m_apRSSIList.begin();
        while (i != m_apRSSIList.end())
        {
            /// Check if the data is obsolete (over 10 minutes old). If so, erase it from the hashtable.
            if(QDateTime::fromMSecsSinceEpoch((i.value().second + Q_INT64_C(600)) * Q_INT64_C(1000)) < QDateTime::currentDateTimeUtc())
            {
                i = m_apRSSIList.erase(i);
            }
            else
            {
                QVariantMap ap;
                ap.insert("AccessPointId", i.key());
                ap.insert("Rssi", i.value().first);
                ap.insert("Timestamp", i.value().second);
                aps.append(ap);
                ++i;
            }
        }
    }

    /// Create a new request
    request = new RestRequest(m_restRequestTimeout);
    m_backend->putSCAPStatus(m_apId, aps, beacons, m_contentList.latestRevision(), request);
    QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
    request->timer.start();
    m_backendRequests.append(request);
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
}


bool SC1_Core::removeDoneBeaconAction(const QString &actionID)
{
    if(m_beaconActionList.isEmpty()) return true; /// or false?
    else
    {
        /// Find the right Action object in the queue
        for(int i = 0; i < m_beaconActionList.count(); i++)
        {
            if(m_beaconActionList.at(i)->actionID() == actionID)
            {
                /// Action found, check if it is actually done (should always be?), then remove & delete it
                if(m_beaconActionList.at(i)->isDone())
                {
                    delete m_beaconActionList.takeAt(i);
                    return true;
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tried to delete an Beacon Action that was not done!";
                    return false;
                }
            }
        }
    }
    /// Action not found
    return false;
}


void SC1_Core::beaconActionFailed(const QString &actionID, bool local, const QString &failMessage, const QString &actionDetails)
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "An Beacon Action has failed!";

//    /// Reset m_pendingAction
//    /// @todo What if the ActionID's don't match?! :O
//    if(m_pendingAction != NULL && m_pendingAction->actionID() == actionID) m_pendingAction = NULL;

    if(local)
    {
        /// @note Can we just delete locally created Beacon Actions like this when they fail?
        this->beaconActionDone(actionID, local);
        this->logAPEvent(Client::ErrorEvent, "A locally created Beacon Action has failed:" + failMessage, actionDetails);
    }
    else
    {
        this->logAPEvent(Client::ErrorEvent, "A Beacon Action, ID " + actionID + "has failed:" + failMessage, actionDetails);
    }
}
