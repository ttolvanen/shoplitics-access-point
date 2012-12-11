#include "p2d_core.h"

P2D_Core::P2D_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                    BackendRESTConnection *backend, BackendRESTConnection *rtlsBackend, QString apID, QObject *parent) :
     ControllerCore(comm, endpoint, client, server, disp, backend, apID, parent)
{
//    /// Read IMEI code from 3G modem
//#if defined(Q_WS_QWS)
//    readIMEI();
//#endif

    /// Write APID/IMEI as the UID
    m_server->setUID(apID.toULongLong(0, 16));
    /// Check if read was ok
    quint64 uid;
    uid = m_server->UID();
    qDebug() << "UID read from gateway" << QByteArray::number(uid, 16);

    m_rtlsBackend = rtlsBackend;

    m_nmeaDataCounter = 0;
    m_queryCounter = 0;

    /// Set default values for NMEA variables
//    m_timestamp = QDateTime::fromString("1994-06-13T22:05:16", Qt::ISODate);
    m_timestamp = "";
    m_status = "V";
    m_latitude = ",";/*"5133.82,N";*/
    m_longitude = ",";/*"00042.24,W";*/
    m_speedInKnots = "";/*173.8;*/
    m_course = "";/*231.8;*/
    m_datestamp = "";
    m_magneticVariation = ",";/*"004.2,W";*/
    m_checksum = "";/*70;*/

//    /// Set DLLS flag in Network Configuration Settings ISF 0x00
//    /// @note Is this necessary? The bit should be set by the uC code.
//    quint8 frameConf = m_server->defaultFrameConfig();
//    if(frameConf != 0xFF)   /// 0xFF == read fail
//    {
//        /// Check if the flag is already on
//        if(!(frameConf & 0x40))
//        {
//            m_server->setDefaultFrameConfig(frameConf | 0x40);
//        }
//    }


//    /** Construct the MPipe messages needed for the Query "Job" **/
//    /// New session
//    m_sessionMsg = new MPipe_System_NewSession(true);
//    m_sessionMsg->setSessionData(0x12, 0xFF, 0xFF, 0x40, 0x40, 220, QByteArray(1,(char)0x81));


//    /// Open request
//    /// @todo Change BROADCAST to ANYCAST when the tag clock can be set
//    /// @todo Check if MPipe_System_OpenRequest class supports ANYCAST & MULTICAST!
////    m_requestMsg = new MPipe_System_OpenRequest(SystemAPI::BROADCAST, true);
//    m_requestMsg = new MPipe_System_OpenRequest(SystemAPI::ANYCAST, true);
//    m_requestMsg->setAnycastData(0, 0, QByteArray(), QByteArray());

//    /// Command template
//    m_commandMsg = new MPipe_Query_PutCommand(true);
//    m_commandMsg->setCommandData(QueryAPI::CmdType_NA2PRequest, QueryAPI::Opcode_FileFileCollection, QueryAPI::CAType_RAIND, false, false);

//    /// Dialog template
//    QByteArray tempRespChanList;
//    m_dialogMsg = new MPipe_Query_PutDialog(true);
//    /// Dialog timeout should be the same or less than the session timeout!
//    m_dialogMsg->setDialogData(200, tempRespChanList);

//    /// ISF Query template
//    /// @note This needs to be updated for every query!
//    QByteArray tempComp;
//    m_queryMsg = new MPipe_Query_PutQuery(true);
//    queryMsg.setQueryData(QueryAPI::CompType_Arithmetic, QueryAPI::CompParam_GreaterThan, tempComp);

//    /// ISF comparison template
//    /// Compare UID
//    m_isfCompMsg = new MPipe_Query_PutISFComp(true);
//    m_isfCompMsg->setCompareData(false, 0x03, 0);   /// 0x03 == Real Time Scheduler

//    /// ISF call template
//    m_isfCallMsg = new MPipe_Query_PutISFCall(true);
//    m_isfCallMsg->setCallData(false, 0xD2, 2, 0);   /// 0xD2 == ag_voltage_file

//    /// Close request
//    m_closeRequestMsg = new MPipe_System_CloseRequest(true);

//    /// Begin dialog
//    m_startFloodMsg = new MPipe_System_StartFlood(m_defaultSyncTrainLength, false);
//    m_comm->setSynctrainLength(m_defaultSyncTrainLength);

    m_comm->setChannelID(0x12);
    m_comm->setSessionTimeout(220);
    m_comm->setDialogResponseTimeout(200);
    m_comm->setClientResponseTimeout(220 + m_defaultSyncTrainLength + 10);
    m_comm->setSubnet(0xFF);
    m_comm->setSubnetMask(0xFF);
    m_comm->setFrameControlFlags(0x40);
    m_comm->setFrameControlFlagMask(0x40);
//    m_comm->setDllsHeader(QByteArray(1,(char)0x81));
    m_comm->setDllsHeader(QByteArray(1,(char)0x01));
    m_comm->setSynctrainLength(m_defaultSyncTrainLength);
    m_queryInterval = 1015;

    m_queryTimer = new QTimer(this);
    QObject::connect(m_queryTimer, SIGNAL(timeout()), this, SLOT(queryForTags()));
    m_queryTimer->setInterval(m_queryInterval);
    m_queryTimer->start();
}

P2D_Core::P2D_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                 BackendRESTConnection *backend, BackendRESTConnection *rtlsBackend, const QVariantMap &data, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, data.value("P2D_Core").toMap(), parent)
{
//    /// Read IMEI code from 3G modem
//#if defined(Q_WS_QWS)
//    readIMEI();
//#endif
    QVariantMap p2dSettings = data.value("P2D_Core").toMap();
    /// Override APID set in ControllerCore
    if(p2dSettings.contains("APID"))
    {
        m_apID = p2dSettings.value("APID").toString();
    }

    m_server->setUID(m_apID.toULongLong(0, 16));
    /// Check if write was ok
    quint64 uid;
    uid = m_server->UID();
    qDebug() << "UID read from gateway" << QByteArray::number(uid, 16);

    m_rtlsBackend = rtlsBackend;

    m_nmeaDataCounter = 0;
    m_queryCounter = 0;

    /// Set default values for NMEA variables
//    m_timestamp = QDateTime::fromString("1994-06-13T22:05:16", Qt::ISODate);
    m_status = "V";
    m_latitude = "";/*"5133.82,N";*/
    m_longitude = "";/*"00042.24,W";*/
    m_speedInKnots = "";/*173.8;*/
    m_course = "";/*231.8;*/
    m_magneticVariation = "";/*"004.2,W";*/
    m_checksum = "";/*70;*/

    /// Load parameters from "data"

    if(p2dSettings.contains("SessionTimeout"))
    {
        m_comm->setSessionTimeout(p2dSettings.value("SessionTimeout").toUInt());
    }
    else
    {
        m_comm->setSessionTimeout(220);
    }

    if(p2dSettings.contains("DialogTimeout"))
    {
        m_comm->setDialogResponseTimeout(p2dSettings.value("DialogTimeout").toUInt());
    }
    else
    {
        m_comm->setDialogResponseTimeout(200);
    }

    if(p2dSettings.contains("Subnet"))
    {
        m_comm->setSubnet(p2dSettings.value("Subnet").toUInt());
    }
    else
    {
        m_comm->setSubnet(0xFF);
    }

    if(p2dSettings.contains("SubnetMask"))
    {
        m_comm->setSubnetMask(p2dSettings.value("SubnetMask").toUInt());
    }
    else
    {
        m_comm->setSubnetMask(0xFF);
    }

    if(p2dSettings.contains("QueryChannel"))
    {
        m_comm->setChannelID(p2dSettings.value("QueryChannel").toUInt());
    }
    else
    {
        m_comm->setChannelID(0x12);
    }

    if(p2dSettings.contains("QueryInterval"))
    {
        m_queryInterval = p2dSettings.value("QueryInterval").toUInt();
    }
    else
    {
         m_queryInterval = 1015;
    }

    m_comm->setClientResponseTimeout(m_comm->sessionTimeout() + m_defaultSyncTrainLength + 10);

    m_comm->setFrameControlFlags(0x40);
    m_comm->setFrameControlFlagMask(0x40);
//    m_comm->setDllsHeader(QByteArray(1,(char)0x81));
    m_comm->setDllsHeader(QByteArray(1,(char)0x01));
    m_comm->setSynctrainLength(m_defaultSyncTrainLength);

    /// newActions must be called here instead of the base class constructor because newActions is pure virtual in the base class
    /// and since this class isn't constructed yet it can't call this class' newActions
    this->newActions(p2dSettings.value("APActions"));

    m_queryTimer = new QTimer(this);
    QObject::connect(m_queryTimer, SIGNAL(timeout()), this, SLOT(queryForTags()));
    m_queryTimer->setInterval(m_queryInterval);
    m_queryTimer->start();

    /// Call the actionHandler to run Actions that were (possibly) loaded
    this->actionHandler();
}

void P2D_Core::backendResponseHandler(int serverID, bool ok, quint32 requestID, QVariant responseData)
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
                case BackendRESTConnection::PutGPSFix:
                    /// Check if the request was successful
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
    else if(serverID == 1)
    {
        if(!m_rtlsRequests.isEmpty())
        {
            /// Find the corresponding RESTRequest struct from the list
            RESTRequest *request = NULL;
            int i;
            for (i = 0; i < m_rtlsRequests.length(); i++)
            {
                if(m_rtlsRequests.at(i)->requestID == requestID)
                {
                    /// Request found, jump out of the for loop
                    request = m_rtlsRequests.at(i);
                    break;
                }
            }
            if(request == NULL)
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Could not find a RESTRequest object for a RTLS REST response";
                return;
            }

            /// Check the request type and handle the response accordingly
            /// @note Failed requests are not handled here, they are handled in the request timeout handler.
            ///       Therefore we only stop the request timer if the request is successful (or if we don't want to retry it).
            switch(request->requestType)
            {
                case BackendRESTConnection::PostRTLS:
                /// Check if the request was successful
                if(ok)
                {
                    request->timer.stop();
                    m_rtlsRequests.removeAll(request);
                    delete request;
                }
                break;

                default:
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Unsupported or unknown request type found in m_rtlsRequests list";
                break;
            }
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Received an unexpected response from the backend";
        }
    }
}

void P2D_Core::newActions(const QVariant &actionsJSON)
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
//        if(targetID == m_apID)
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
            if(a.toMap().value("ActionType").toInt() == Action::GetAPParametersActionType)
            {
                if(m_backendRequests.count() < m_maxBackendRequests)
                {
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
                Action *action = new APFirmwareAction(a.toMap());
                /// Set interface objects, (only DASH7Client & DASH7Server needed)
                action->setInterfaceObjects(NULL, m_client, NULL, NULL, m_server);
                /// Connect signals
                QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(apActionDone(QString,bool)));
                QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(apActionFailed(QString,bool,QString,QString)));
                QObject::connect(action, SIGNAL(saveAndReboot()), this, SLOT(shutDown()));
                m_apActions.append(action);
            }
            else if(a.toMap().value("ActionType").toInt() == Action::ISFBActionType)
            {
                Action *action = new ISFBAction(a.toMap());
                action->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display, m_server);
                QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(apActionDone(QString,bool)));
                QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(apActionFailed(QString,bool,QString,QString)));
                m_apActions.append(action);
            }
            else
            {
                /// ERROR
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown or unsupported Content Action received from backend. Ignoring";
            }

            /// Update m_latestActionID
            /// @todo HANDLE INT OVERFLOW!
            if(a.toMap().value("ActionSerialNumber").toString().toULongLong(/*0,16*/) >= m_latestActionID + 1)
            {
                m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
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


void P2D_Core::saveControllerData() const
{
    QVariantMap data;
    data.insert("BackendRESTConnection", m_backend->toMap());
    data.insert("RTLSBackendRESTConnection", m_rtlsBackend->toMap());
    data.insert("P2D_Core", this->toMap());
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

QVariantMap P2D_Core::toMap() const
{
    QVariantMap map = ControllerCore::toMap();

    /// @todo (Some of) these Client values should probably be saved in the ControllerCore::toMap-method rather than here!
    map.insert("DialogTimeout", m_comm->dialogResponseTimeout());
    map.insert("SessionTimeout", m_comm->sessionTimeout());
    map.insert("Subnet", m_comm->subnet());
    map.insert("SubnetMask", m_comm->subnetMask());

    map.insert("QueryChannel", m_comm->channelID());

    map.insert("QueryInterval", m_queryInterval);

    return map;
}



void P2D_Core::queryForTags()
{
    /// @todo Check if there is already a pending query "job" in the BasicCommunication
    if(m_comm->pendingJobCount() > 0)
    {
        if(++m_queryCounter >= 2)
        {
            /// Purge the BasicCommunication Job Queue
            m_comm->flushJobQueue();
        }
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Couldn't start new query, there already was a pending queries";
        return;
    }
    m_queryCounter = 0;

    qint32 currentTime = QDateTime::currentDateTimeUtc().addSecs(600).toMSecsSinceEpoch() / 1000;
    QByteArray time; /*= QByteArray::fromRawData((char*)&currentTime, 4);*/ /*QByteArray::number((qint32)(QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() / 1000), 16);*/
    time.append(*((quint8*)(&currentTime)+3));
    time.append(*((quint8*)(&currentTime)+2));
    time.append(*((quint8*)(&currentTime)+1));
    time.append(*(quint8*)&currentTime);

    m_comm->anycastRead(0xD2, ALP::ISFB, 0, 2, 0x03, ALP::ISFB, 0, QueryAPI::CAType_RAIND, false, false, QueryAPI::CompType_Arithmetic, QueryAPI::CompParam_GreaterThan, time, true, false);

//    /// Create a new ISFQuery Job for BasicCommunication using the "custom Job interface"
//    uint jobNo = m_comm->addJob(0x02, false);  /// 0x02 = readJob @todo move Job::Jobtype enum to common.h?

//    /// New session
//    if(!m_comm->addMessageToJob(jobNo, *m_sessionMsg))
//    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add New Session message to the BasicCommunication Job";
//        m_comm->removeJob(jobNo);
//        return;
//    }

//    /// Open request
//    /// @todo Change BROADCAST to MULTICAST when the tag clock can be set
//    /// @todo Check if MPipe_System_OpenRequest class supports MULTICAST!
//    if(!m_comm->addMessageToJob(jobNo, *m_requestMsg))
//    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Open Request message to the BasicCommunication Job";
//        m_comm->removeJob(jobNo);
//        return;
//    }

//    /// Command template
//    /// @todo Check if we need command extension & if MPipe_Query_PutCommand class supports it!
//    if(!m_comm->addMessageToJob(jobNo, *m_commandMsg))
//    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put Command template message to the BasicCommunication Job";
//        m_comm->removeJob(jobNo);
//        return;
//    }

//    /// Dialog template
//    if(!m_comm->addMessageToJob(jobNo, *m_dialogMsg))
//    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put Dialog template message to the BasicCommunication Job";
//        m_comm->removeJob(jobNo);
//        return;
//    }

//    /// ISF Query template
//    qint32 currentTime = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() / 1000;
//    QByteArray time; /*= QByteArray::fromRawData((char*)&currentTime, 4);*/ /*QByteArray::number((qint32)(QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() / 1000), 16);*/
//    time.append(*((quint8*)(&currentTime)+3));
//    time.append(*((quint8*)(&currentTime)+2));
//    time.append(*((quint8*)(&currentTime)+1));
//    time.append(*(quint8*)&currentTime);
//    m_queryMsg->setQueryData(QueryAPI::CompType_Arithmetic, QueryAPI::CompParam_GreaterThan, time);
//    if(!m_comm->addMessageToJob(jobNo, *m_queryMsg))
//    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put ISF Query template message to the BasicCommunication Job";
//        m_comm->removeJob(jobNo);
//        return;
//    }

//    /// ISF comparison template
//    if(!m_comm->addMessageToJob(jobNo, *m_isfCompMsg))
//    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put ISF Comparison template message to the BasicCommunication Job";
//        m_comm->removeJob(jobNo);
//        return;
//    }

//    /// ISF call template
//    if(!m_comm->addMessageToJob(jobNo, *m_isfCallMsg))
//    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put ISF Call template message to the BasicCommunication Job";
//        m_comm->removeJob(jobNo);
//        return;
//    }

//    /// Close request
//    if(!m_comm->addMessageToJob(jobNo, *m_closeRequestMsg))
//    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Close Request message to the BasicCommunication Job";
//        m_comm->removeJob(jobNo);
//        return;
//    }

//    /// Begin dialog
//    if(!m_comm->addMessageToJob(jobNo, *m_startFloodMsg))
//    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Close Request message to the BasicCommunication Job";
//        m_comm->removeJob(jobNo);
//        return;
//    }

//    /// Run job
//    if(!m_comm->runJob(jobNo))
//    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to start the BasicCommunication Job";
//        m_comm->removeJob(jobNo);
//        return;
//    }
}


void P2D_Core::messageHandler(const MPipeMessage &receivedMsg)
{
    /// Call base class handler first
    ControllerCore::messageHandler(receivedMsg);

    /// Check if this was an ISF Query Response
    if(receivedMsg.DirectiveID() == ALP::DirID_Response && receivedMsg.DirectiveCMD() == ALP::DirCMD_ISFQueryResponse)
    {
        MPipe_Response_ISFQuery *responseMsg = (MPipe_Response_ISFQuery*)&receivedMsg;

        QString tagID = responseMsg->getSenderID();
        qint8 rssi = responseMsg->getRSSI();
        quint8 fileID, offset;
        QByteArray data;

        if(responseMsg->getPayloadData(fileID, offset, data))
        {
            if(fileID == 0xD2 && offset == 0/* && data.length() == 2*/)  /// 0xD2 == ag_voltage_file
            {
                /// Parse dada
                quint8 voltage = data.data()[0];

                QVariantMap nmeaMsg;
                nmeaMsg.insert("Alias", "ALIAS");
                if(m_status == "V")
                {
                    /// Calculate checksum
                    QByteArray tempNMEA = "GPRMC,";
                    QDateTime currentTimestamp = QDateTime::currentDateTimeUtc();
                    tempNMEA.append(currentTimestamp.time().toString("HHmmss"));
                    tempNMEA.append(",V,,,,,,,");
                    tempNMEA.append(currentTimestamp.date().toString("ddMMyy"));
                    tempNMEA.append(",,");
                    QString checksum = QString::number(calculateNMEAChecksum(tempNMEA),16).toUpper();
                    while(checksum.length() < 2) checksum.prepend("0");

//                    qDebug() << tempNMEA;
//                    tempNMEA.append("*");
//                    tempNMEA.append(QByteArray::number(checksum));
                    qDebug() << "Current timestamp:" << currentTimestamp.toString(Qt::ISODate);
                    nmeaMsg.insert("Timestamp", currentTimestamp.toString(Qt::ISODate));
                    nmeaMsg.insert("Status", "V");
                    nmeaMsg.insert("Latitude", "");
                    nmeaMsg.insert("Longitude", "");
                    nmeaMsg.insert("SpeedInKnots", "");
                    nmeaMsg.insert("Course", "");
                    nmeaMsg.insert("MagneticVariation", "");
                    nmeaMsg.insert("Checksum", checksum);

//                    /// @test
//                    nmeaMsg.insert("RawMessage", tempNMEA);
                }
                else
                {
                    /// Calculate checksum
                    QByteArray tempNMEA = "GPRMC,";
                    tempNMEA.append(m_timestamp + ",");
                    tempNMEA.append("A,");
                    if(m_latitude.isEmpty())
                    {
                        m_latitude = ",";
                    }
                    tempNMEA.append(m_latitude + ",");
                    if(m_longitude.isEmpty())
                    {
                        m_longitude = ",";
                    }
                    tempNMEA.append(m_longitude + ",");
                    tempNMEA.append(m_speedInKnots + ",");
                    tempNMEA.append(m_course + ",");
                    tempNMEA.append(m_datestamp + ",");
                    if(m_magneticVariation.isEmpty())
                    {
                        m_magneticVariation = ",";
                    }
                    tempNMEA.append(m_magneticVariation);
                    QString checksum = QString::number(calculateNMEAChecksum(tempNMEA),16).toUpper();
                    while(checksum.length() < 2) checksum.prepend("0");

                    QDateTime timestampToBackend = QDateTime::fromString(m_timestamp + m_datestamp, "HHmmssddMMyy");
                    timestampToBackend.setTimeSpec(Qt::UTC);
                    if(timestampToBackend.date().year() < 2000) timestampToBackend = timestampToBackend.addYears(100);   /// Add 100 years, because Qt parses two digit years as 1900-1999
                    qDebug() << "Current timestamp:" << timestampToBackend.toString(Qt::ISODate);
                    nmeaMsg.insert("Timestamp", timestampToBackend.toString(Qt::ISODate));
                    nmeaMsg.insert("Status", m_status);
                    nmeaMsg.insert("Latitude", m_latitude);
                    nmeaMsg.insert("Longitude", m_longitude);
                    nmeaMsg.insert("SpeedInKnots", m_speedInKnots);
                    nmeaMsg.insert("Course", m_course);
                    nmeaMsg.insert("MagneticVariation", m_magneticVariation);
                    nmeaMsg.insert("Checksum", checksum);
//                    nmeaMsg.insert("Checksum", QString::number(m_checksum, 16).toUpper());

//                    /// @test
//                    nmeaMsg.insert("RawMessage", tempNMEA);
                }

                if(m_rtlsRequests.count() < m_maxBackendRequests)
                {
                    RESTRequest *request = new RESTRequest(m_restRequestTimeout);
                    m_rtlsBackend->postRTLS(m_apID, tagID, rssi, voltage, nmeaMsg, request);
                    QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                    request->timer.start();
                    m_rtlsRequests.append(request);
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current rtls request count:" << m_rtlsRequests.count();
                }
            }
        }
    }
}

void P2D_Core::setParameters(const QVariantMap &parameters)
{
    ControllerCore::setParameters(parameters);
    if(parameters.contains("RtlsParameters"))
    {
        QVariantMap rtlsParams = parameters.value("RtlsParameters").toMap();
        if(rtlsParams.contains("DialogTimeout"))
        {
            m_comm->setDialogResponseTimeout(rtlsParams.value("DialogTimeout").toUInt());
        }

        if(rtlsParams.contains("QueryChannel"))
        {
            m_comm->setChannelID(rtlsParams.value("QueryChannel").toUInt());
        }

        if(rtlsParams.contains("QueryInterval"))
        {
            m_queryInterval = rtlsParams.value("QueryInterval").toInt();
            m_queryTimer->setInterval(m_queryInterval);
        }

        if(rtlsParams.contains("SessionTimeout"))
        {
            m_comm->setSessionTimeout(rtlsParams.value("SessionTimeout").toUInt());
        }

        if(rtlsParams.contains("Subnet"))
        {
            m_comm->setSubnet(rtlsParams.value("Subnet").toUInt());
        }

        if(rtlsParams.contains("SubnetMask"))
        {
            m_comm->setSubnetMask(rtlsParams.value("SubnetMask").toUInt());
        }

        /// @test Commented for testing purposes. Uncomment in final version!
//        m_backupTimer->start(); /// Restart timer
//        this->saveControllerData();
    }
}


void P2D_Core::parseNMEA(const QVariantMap &nmea)
{
    /// Check validity
    if(isValidNMEA(nmea))
    {
//        m_status = nmea.value("Validity").toString();
        int tempStatus = 0;
//        qDebug() << "Validity from GPS:" << m_status;
        if(nmea.value("Validity").toString() == "A")
        {
            tempStatus = 1;
//            qDebug() << "Raw Timetamp from GPS" << nmea.value("TimeStamp").toByteArray();
//            qDebug() << "Raw Datetamp from GPS" << nmea.value("DateStamp").toByteArray();
            m_timestamp = nmea.value("TimeStamp").toString();
//            m_timestampToBackend = QDateTime::fromString(nmea.value("TimeStamp").toString()
//                                                + nmea.value("DateStamp").toString(), "HHmmssddMMyy");
//            m_timestampToBackend.setTimeSpec(Qt::UTC);
//            qDebug() << "DateTimeStamp from GPS:" << m_timestamp.toString(Qt::ISODate);

            m_latitude = nmea.value("Latitude").toString();
//            qDebug() << "Latitude from GPS:" << m_latitude;
            m_longitude = nmea.value("Longitude").toString();
//            qDebug() << "Longitude from GPS:" << m_longitude;
//            m_speedInKnots = nmea.value("Speed").toDouble();
            m_speedInKnots = nmea.value("Speed").toString();
            qDebug() << "Speed from GPS:" << m_speedInKnots;
//            m_course = nmea.value("Course").toDouble();
            m_course = nmea.value("Course").toString();
            qDebug() << "Course from GPS:" << m_course;
            m_datestamp = nmea.value("DateStamp").toString();

            m_magneticVariation = nmea.value("Variation").toString();
//            qDebug() << "Magnetic variation from GPS:" << m_magneticVariation;
//            m_checksum = nmea.value("Checksum").toString().toInt(0, 16);
            m_checksum = nmea.value("Checksum").toString();
            qDebug() << "Checksum from GPS" << m_checksum;
//            qDebug() << "Checksum from GPS:" << QString::number(m_checksum, 16);
        }
        else if(m_status == "V")
        {
            tempStatus = 2;
            /// No GPS fix
//            m_status = nmea.value("Validity").toString();
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Erroneous Status value received from NMEAReader";
        }
        /// Check if fix status has changed or 300 nmea messages have been received
        if(nmea.value("Validity").toString() != m_status || ++m_nmeaDataCounter >=300)
        {
            m_status = nmea.value("Validity").toString();
            /// Send GPS Fix message to backend
            m_nmeaDataCounter = 0;

            if(m_backendRequests.count() < m_maxBackendRequests)
            {
                RESTRequest *request = new RESTRequest(m_restRequestTimeout);
                m_backend->putGPSFix(m_apID, m_latitude, m_longitude, tempStatus, QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
                QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                request->timer.start();
                m_backendRequests.append(request);
            }
        }
    }
}

/// @obsolete The IMEI is read from a file now during program boot
void P2D_Core::readIMEI()
{
    QFile modemPort("/dev/ttyUSB2");
    if (!modemPort.open(QIODevice::ReadWrite | QIODevice::Unbuffered))
    {
        /// @todo Inform backend of error (how, we don't know the apID?)
        qFatal("ERROR. Failed to read IMEI code from 3G modem");
//        return;
    }
    else
    {
//        m_socketNotifier = new QSocketNotifier(m_nmeaPort->handle(), QSocketNotifier::Read, this);
//        /// If connection is successful then connect signal
//        connect(m_socketNotifier, SIGNAL(activated(int)), this, SLOT(onReadyRead()));
//        m_socketNotifier->setEnabled(true);
        modemPort.write("AT+CGSN\r");
        QByteArray imei = modemPort.read(25);

        qDebug() << "IMEI code read from modem" << imei;

        /// Because of crazy buffering reasons the command we wrote will also be in the "response"
        /// Therefore we remove that and all whitespace before we use the save the code as the APID
        imei.replace("AT+CGSN","");
        imei = imei.simplified();

        m_apID = imei;
        qDebug() << "Parsed IMEI code" << m_apID;
        modemPort.close();
    }
}

int P2D_Core::calculateNMEAChecksum(const QByteArray &data)
{
    const char * dataPtr = data.data();
    int checksum = 0;
    for(int i=0; i<data.length(); i++)
    {
        checksum ^= dataPtr[i];
    }

    qDebug() << "NMEAMessage:" << data << "*" << QByteArray::number(checksum, 16);
    return checksum;
}

bool P2D_Core::isValidNMEA(const QVariantMap &nmea)
{
    /// Checksum is checked in NMEAReader so do we need to check it here? Do we even need to to this validity check here at all?
    if(!nmea.contains("Validity")) return false;
    if(nmea.value("Validity").toString().isEmpty()) return false;
    bool validity;
    if(nmea.value("Validity").toString() == "A") validity = true;
    else if(nmea.value("Validity").toString() == "V") validity = false;
    else return false;

    /// @note The checksum is most likely false here because we don't parse the "mode" field at the moment and the timestamp might be missing the millisecond-part
    if(!nmea.contains("Checksum")) return false;
    if(!nmea.contains("TimeStamp")) return false;
    if(!nmea.contains("Latitude")) return false;
    if(!nmea.contains("Longitude")) return false;
    if(!nmea.contains("Speed")) return false;
    if(!nmea.contains("Course")) return false;
    if(!nmea.contains("DateStamp")) return false;
    if(!nmea.contains("Variation")) return false;

    if(validity)
    {
        /// No need to check these if no GPS fix
        if(nmea.value("TimeStamp").toString().isEmpty()) return false;
        if(nmea.value("Latitude").toString().isEmpty())  return false;
        if(nmea.value("Longitude").toString().isEmpty()) return false;
        if(nmea.value("DateStamp").toString().isEmpty()) return false;
    }
    return true;
}

void P2D_Core::retryRequest(RESTRequest *request)
{
    /// Check the request type and then redo it
    switch(request->requestType)
    {
        case BackendRESTConnection::PostRTLS:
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
                    /// @note Will the software crash when reply::deleteLater is called in the request finished handler because request is deleted here?
            //            request->reply->deleteLater();
            //            request
                }
            }

            RESTRequest *test = 0;
            /// Remove the request from the m_rtlsRequests list
            for (int i = 0; i < m_rtlsRequests.length(); i++)
            {
                if(m_rtlsRequests.at(i)->requestID == request->requestID)
                {
                    /// Request found, jump out of the for loop
                    test = m_rtlsRequests.takeAt(i);
                    break;
                }
            }
            if(test == 0)
            {
                qDebug() << "ERROR!";
            }

            if(m_rtlsRequests.count() < m_maxBackendRequests)
            {
                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
                m_rtlsBackend->postRTLS(request->parameters.at(0).toString(), request->parameters.at(1).toString(), request->parameters.at(2).toUInt(),
                                        request->parameters.at(3).toUInt(), request->parameters.at(4).toMap(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                newreq->timer.start();
                m_rtlsRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current rtls request count:" << m_rtlsRequests.count();
            }
        }
        break;

        /// Should this be moved to ControllerCore::retryRequest?
        case BackendRESTConnection::PutGPSFix:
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

            RESTRequest *test = 0;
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
                qDebug() << "ERROR!";
            }

            if(m_backendRequests.count() < m_maxBackendRequests)
            {
                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
                m_backend->putGPSFix(request->parameters.at(0).toString(), request->parameters.at(1).toString(), request->parameters.at(2).toString(),
                                     request->parameters.at(3).toInt(), request->parameters.at(4).toString(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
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

void P2D_Core::apActionDone(const QString &actionID, bool local)
{
    /// If this was a CC430 FW update, then we need to rewrite the UID
    foreach (Action *a, m_apActions)
    {
        if(a->actionID() == actionID)
        {
            if(a->type() == Action::APFirmwareActionType)
            {
                if(((APFirmwareAction*)a)->firmwareType() == "Cc430")
                {
                    int i = 0;
                    bool result = false;
                    do
                    {
                        result = m_server->setUID(m_apID.toULongLong(0, 16));
                        Client::SleeperThread::msleep(10);
                    } while(!result && (++i < 5));

                    /// UID change failed, report to backend
                    if(!result)
                    {
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Failed to write UID after CC430 FW update!";
                        this->logAPEvent(Client::ErrorEvent, "Failed to write UID after CC430 FW update", "");
                    }
                }
            }
        }
    }
    /// Call the base class method
    ControllerCore::apActionDone(actionID, local);
}
