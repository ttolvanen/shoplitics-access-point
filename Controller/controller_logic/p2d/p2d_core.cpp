#include "p2d_core.h"

P2D_Core::P2D_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                    BackendRESTConnection *backend, QString apID, QObject *parent) :
     ControllerCore(comm, endpoint, client, server, disp, backend, apID, parent)
{
    /// Read IMEI code from 3G modem
#if defined(Q_WS_QWS)
    readIMEI();
#endif

    /// Set correct radio channel (unused, radio channel set manually in Controller?)
    m_comm->setChannelID(0x12);

    m_nmeaDataCounter = 0;

    /// Set default values for NMEA variables
//    m_timestamp = QDateTime::fromString("1994-06-13T22:05:16", Qt::ISODate);
    m_status = "V";
    m_latitude = "";/*"5133.82,N";*/
    m_longitude = "";/*"00042.24,W";*/
    m_speedInKnots = 0;/*173.8;*/
    m_course = 0;/*231.8;*/
    m_magneticVariation = "";/*"004.2,W";*/
    m_checksum = 0;/*70;*/

    /// Set DLLS flag in Network Configuration Settings ISF 0x00
    /// @note Is this necessary? The bit should be set by the uC code.
//    quint8 frameConf = m_server->defaultFrameConfig();
//    if(frameConf != 0xFF)   /// 0xFF == read fail
//    {
//        /// Check if the flag is already on
//        if(!(frameConf & 0x40))
//        {
//            m_server->setDefaultFrameConfig(frameConf | 0x40);
//        }
//    }

    /** Construct the MPipe messages needed for the Query "Job" **/
    /// New session
    m_sessionMsg = new MPipe_System_NewSession(true);
    m_sessionMsg->setSessionData(0x12, 0xFF, 0xFF, 0x40, 0x40, 220, QByteArray(1,(char)0x01));
    m_comm->setDllsHeader(QByteArray(1,(char)0x01));

    /// Open request
    /// @todo Change BROADCAST to ANYCAST when the tag clock can be set
    /// @todo Check if MPipe_System_OpenRequest class supports ANYCAST & MULTICAST!
//    m_requestMsg = new MPipe_System_OpenRequest(SystemAPI::BROADCAST, true);
    m_requestMsg = new MPipe_System_OpenRequest(SystemAPI::ANYCAST, true);
    m_requestMsg->setAnycastData(0, 0, QByteArray(), QByteArray());

    /// Command template
    m_commandMsg = new MPipe_Query_PutCommand(true);
    m_commandMsg->setCommandData(QueryAPI::CmdType_NA2PRequest, QueryAPI::Opcode_FileFileCollection, QueryAPI::CAType_RAIND, false, false);

    /// Dialog template
    QByteArray tempRespChanList;
    m_dialogMsg = new MPipe_Query_PutDialog(true);
    /// Dialog timeout should be the same or less than the session timeout!
    m_dialogMsg->setDialogData(200, tempRespChanList);

    /// ISF Query template
    /// @note This needs to be updated for every query!
//    QByteArray tempComp;
    m_queryMsg = new MPipe_Query_PutQuery(true);
//    queryMsg.setQueryData(QueryAPI::CompType_Arithmetic, QueryAPI::CompParam_GreaterThan, tempComp);

    /// ISF comparison template
    /// Compare UID
    m_isfCompMsg = new MPipe_Query_PutISFComp(true);
    m_isfCompMsg->setCompareData(false, 0x03, 0);   /// 0x03 == Real Time Scheduler

    /// ISF call template
    m_isfCallMsg = new MPipe_Query_PutISFCall(true);
    m_isfCallMsg->setCallData(false, 0xD2, 2, 0);   /// 0xD2 == ag_voltage_file

    /// Close request
    m_closeRequestMsg = new MPipe_System_CloseRequest(true);

    /// Begin dialog
    m_startFloodMsg = new MPipe_System_StartFlood(m_defaultSyncTrainLength, false);
    m_comm->setSynctrainLength(m_defaultSyncTrainLength);


    m_queryTimer = new QTimer(this);
    QObject::connect(m_queryTimer, SIGNAL(timeout()), this, SLOT(queryForTags()));
    m_queryTimer->setInterval(1015);
    m_queryTimer->start();
}

P2D_Core::P2D_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                 BackendRESTConnection *backend, const QVariantMap &data, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, data, parent)
{
    /// Read IMEI code from 3G modem
#if defined(Q_WS_QWS)
    readIMEI();
#endif

    /// Set correct radio channel
    m_comm->setChannelID(0x12);

    m_nmeaDataCounter = 0;

    /// Set default values for NMEA variables
//    m_timestamp = QDateTime::fromString("1994-06-13T22:05:16", Qt::ISODate);
    m_status = "V";
    m_latitude = "";/*"5133.82,N";*/
    m_longitude = "";/*"00042.24,W";*/
    m_speedInKnots = 0;/*173.8;*/
    m_course = 0;/*231.8;*/
    m_magneticVariation = "";/*"004.2,W";*/
    m_checksum = 0;/*70;*/

    /** Construct the MPipe messages needed for the Query "Job" **/
    /// New session
    m_sessionMsg = new MPipe_System_NewSession(true);
    m_sessionMsg->setSessionData(0x12, 0xFF, 0xFF, 0x40, 0x40, 220, QByteArray(1,(char)0x01));
    m_comm->setDllsHeader(QByteArray(1,(char)0x01));

    /// Open request
//    m_requestMsg = new MPipe_System_OpenRequest(SystemAPI::BROADCAST, true);
    m_requestMsg = new MPipe_System_OpenRequest(SystemAPI::ANYCAST, true);
    m_requestMsg->setAnycastData(0, 0, QByteArray(), QByteArray());

    /// Command template
    m_commandMsg = new MPipe_Query_PutCommand(true);
    m_commandMsg->setCommandData(QueryAPI::CmdType_NA2PRequest, QueryAPI::Opcode_FileFileCollection, QueryAPI::CAType_RAIND, false, false);

    /// Dialog template
    QByteArray tempRespChanList;
    m_dialogMsg = new MPipe_Query_PutDialog(true);
    /// Dialog timeout should be the same or less than the session timeout!
    m_dialogMsg->setDialogData(200, tempRespChanList);

    /// ISF Query template
    /// @note This needs to be updated for every query!
//    QByteArray tempComp;
    m_queryMsg = new MPipe_Query_PutQuery(true);
//    queryMsg.setQueryData(QueryAPI::CompType_Arithmetic, QueryAPI::CompParam_GreaterThan, tempComp);

    /// ISF comparison template
    /// Compare UID
    m_isfCompMsg = new MPipe_Query_PutISFComp(true);
    m_isfCompMsg->setCompareData(false, 0x03, 0);   /// 0x03 == Real Time Scheduler

    /// ISF call template
    m_isfCallMsg = new MPipe_Query_PutISFCall(true);
    m_isfCallMsg->setCallData(false, 0xD2, 4, 0);   /// 0xD2 == ag_voltage_file

    /// Close request
    m_closeRequestMsg = new MPipe_System_CloseRequest(true);

    /// Begin dialog
    m_startFloodMsg = new MPipe_System_StartFlood(m_defaultSyncTrainLength, false);
    m_comm->setSynctrainLength(m_defaultSyncTrainLength);

    /// @todo Load parameters from "data"


    m_queryTimer = new QTimer(this);
    QObject::connect(m_queryTimer, SIGNAL(timeout()), this, SLOT(queryForTags()));
    m_queryTimer->setInterval(10000);
    m_queryTimer->start();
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
        if(targetID == m_apID)
//        if(a.toMap().value("AccessPoint").toString() == m_apID)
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
}


void P2D_Core::saveControllerData() const
{

}

QVariantMap P2D_Core::toMap() const
{
    QVariantMap map = ControllerCore::toMap();
    return map;
}



void P2D_Core::queryForTags()
{
    /// @todo Check if there is already a pending query "job" in the BasicCommunication
    if(m_comm->pendingJobCount() > 0) return;

    /// Create a new ISFQuery Job for BasicCommunication using the "custom Job interface"
    uint jobNo = m_comm->addJob(0x02, false);  /// 0x02 = readJob @todo move Job::Jobtype enum to common.h?

    /// New session
    if(!m_comm->addMessageToJob(jobNo, *m_sessionMsg))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add New Session message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// Open request
    /// @todo Change BROADCAST to MULTICAST when the tag clock can be set
    /// @todo Check if MPipe_System_OpenRequest class supports MULTICAST!
    if(!m_comm->addMessageToJob(jobNo, *m_requestMsg))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Open Request message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// Command template
    /// @todo Check if we need command extension & if MPipe_Query_PutCommand class supports it!
    if(!m_comm->addMessageToJob(jobNo, *m_commandMsg))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put Command template message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// Dialog template
    if(!m_comm->addMessageToJob(jobNo, *m_dialogMsg))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put Dialog template message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// ISF Query template
    qint32 currentTime = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() / 1000;
    QByteArray time; /*= QByteArray::fromRawData((char*)&currentTime, 4);*/ /*QByteArray::number((qint32)(QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() / 1000), 16);*/
    time.append(*((quint8*)(&currentTime)+3));
    time.append(*((quint8*)(&currentTime)+2));
    time.append(*((quint8*)(&currentTime)+1));
    time.append(*(quint8*)&currentTime);
    m_queryMsg->setQueryData(QueryAPI::CompType_Arithmetic, QueryAPI::CompParam_GreaterThan, time);
    if(!m_comm->addMessageToJob(jobNo, *m_queryMsg))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put ISF Query template message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// ISF comparison template
    if(!m_comm->addMessageToJob(jobNo, *m_isfCompMsg))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put ISF Comparison template message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// ISF call template
    if(!m_comm->addMessageToJob(jobNo, *m_isfCallMsg))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put ISF Call template message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// Close request
    if(!m_comm->addMessageToJob(jobNo, *m_closeRequestMsg))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Close Request message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// Begin dialog
    if(!m_comm->addMessageToJob(jobNo, *m_startFloodMsg))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Close Request message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// Run job
    if(!m_comm->runJob(jobNo))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to start the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }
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
                nmeaMsg.insert("Timestamp", m_timestamp.toString(Qt::ISODate));
                nmeaMsg.insert("Status", m_status);
                nmeaMsg.insert("Latitude", m_latitude);
                nmeaMsg.insert("Longitude", m_longitude);
                nmeaMsg.insert("SpeedInKnots", QString::number(m_speedInKnots));
                nmeaMsg.insert("Course", QString::number(m_course));
                nmeaMsg.insert("MagneticVariation", m_magneticVariation);
                nmeaMsg.insert("Checksum", QString::number(m_checksum));

                m_backend->postRTLS(m_apID, tagID, voltage, nmeaMsg);
            }
        }
    }
}

void P2D_Core::setParameters(const QVariantMap &parameters)
{
    ControllerCore::setParameters(parameters);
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
            m_timestamp = QDateTime::fromString(nmea.value("TimeStamp").toString()
                                                + nmea.value("DateStamp").toString(), "HHmmssddMMyy");
            m_timestamp.setTimeSpec(Qt::UTC);
//            qDebug() << "DateTimeStamp from GPS:" << m_timestamp.toString(Qt::ISODate);

            m_latitude = nmea.value("Latitude").toString();
//            qDebug() << "Latitude from GPS:" << m_latitude;
            m_longitude = nmea.value("Longitude").toString();
//            qDebug() << "Longitude from GPS:" << m_longitude;
            m_speedInKnots = nmea.value("Speed").toDouble();
//            qDebug() << "Speed from GPS:" << m_speedInKnots;
            m_course = nmea.value("Course").toDouble();
//            qDebug() << "Course from GPS:" << m_course;
            m_magneticVariation = nmea.value("Variation").toString();
//            qDebug() << "Magnetic variation from GPS:" << m_magneticVariation;
            m_checksum = nmea.value("Checksum").toString().toInt(0, 16);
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
        /// Check if fix status has changed or 20 nmea messages have been received
        if(nmea.value("Validity").toString() != m_status || ++m_nmeaDataCounter >=20)
        {
            m_status = nmea.value("Validity").toString();
            /// Send GPS Fix message to backend
            m_nmeaDataCounter = 0;
            m_backend->putGPSFix(m_apID, m_latitude, m_longitude, tempStatus, QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
        }
    }
}

void P2D_Core::readIMEI()
{
    QFile modemPort("/dev/ttyUSB3");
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

bool P2D_Core::isValidNMEA(const QVariantMap &nmea)
{
    /// Checksum is checked in NMEAReader so do we need to check it here? Do we even need to to this validity check here at all?
    if(!nmea.contains("Validity")) return false;
    if(nmea.value("Validity").toString().isEmpty()) return false;
    bool validity;
    if(nmea.value("Validity").toString() == "A") validity = true;
    else if(nmea.value("Validity").toString() == "V") validity = false;
    else return false;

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
