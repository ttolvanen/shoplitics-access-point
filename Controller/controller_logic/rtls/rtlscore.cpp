#include "rtlscore.h"

#define D0_FILE_SIZE 16

RtlsCore::RtlsCore(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                    BackendRestConnection *backend, QString apID, QObject *parent) :
     ControllerCore(comm, endpoint, client, server, disp, backend, apID, parent),
     /// Construct on/off times with invalid times so the radio is never turned off
     m_radioOnTime(99,99),
     m_radioOffTime(99,99)
{
    /// Initialize this to 100 so we send the extra data when the reportApStatus method is called
    m_backendStatusCounter = 100;

    /// Try to read the ISFB file 0xD0
    m_server->readFromISF(0xD0, 0, 0, m_d0Data);

    m_deviceVoltageBase = 4.0 / 0xFF;

    m_radioPowerDown = false;

    m_heartbeatTimer = new QTimer(this);
    m_heartbeatTimer->setInterval(30000);   ///< 30 seconds
//    m_heartbeatTimer->setInterval(20000);
    QObject::connect(m_heartbeatTimer, SIGNAL(timeout()), this, SLOT(sendHeartbeat()));
    QObject::connect(m_heartbeatTimer, SIGNAL(timeout()), this, SLOT(reportAPStatus()));
    QObject::connect(m_heartbeatTimer, SIGNAL(timeout()), this, SLOT(checkRadioOnOffTimes()));
    m_heartbeatTimer->start();

    m_watchdog = new QTimer(this);
    m_watchdog->setInterval(30000);   ///< 30 seconds
    QObject::connect(m_watchdog, SIGNAL(timeout()), this, SLOT(watchdogTimeout()));
    m_watchdogTimeoutCount = 0;
    m_watchdog->start();

    m_b2bMeasurementTimer = new QTimer(this);
    m_b2bMeasurementTimer->setInterval(6000);   ///< default value that is overridden when a StartRssiMeasurementAction is received from the backend
    QObject::connect(m_b2bMeasurementTimer, SIGNAL(timeout()), this, SLOT(sendB2BMeasurementDataToBackend()));
    m_b2bMeasurementTimer->setSingleShot(true);

    /// Write UID to gateway
    int i = 0;
    while(i < 10 && !m_server->setUID(m_apId.toULongLong(0, 16)))
    {
        Client::SleeperThread::msleep(10);
        i++;
    }
    if(i >= 10)
    {
        m_backend->postApEvent(Client::ErrorEvent, "Could not write UID to the gateway during startup", "");
#ifdef USE_UI
        emit rawOutput("Could not write UID to the gateway during startup");
#else
        qDebug() << "Could not write UID to the gateway during startup";
#endif
    }

    /// Write VID to gateway
    i = 0;
    while(i < 10 && !m_server->setVID(vid().toUShort(0, 16)))
    {
        Client::SleeperThread::msleep(10);
        i++;
    }
    if(i >= 10)
    {
        m_backend->postApEvent(Client::ErrorEvent, "Could not write VID to the gateway during startup", "");
#ifdef USE_UI
        emit rawOutput("Could not write VID to the gateway during startup");
#else
        qDebug() << "Could not write VID to the gateway during startup";
#endif
    }


    sendHeartbeat();
}

RtlsCore::RtlsCore(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                 BackendRestConnection *backend, const QVariantMap &data, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, data.value("Core").toMap(), parent),
    /// Construct on/off times with invalid times so the radio is never turned off
    /// These are overwritten if there are values stored in the conf-file
    m_radioOnTime(99,99),
    m_radioOffTime(99,99)
{
    /// Initialize this to 100 so we send the extra data when the reportApStatus method is called
    m_backendStatusCounter = 100;

    QVariantMap coreData = data.value("Core").toMap();
    if(coreData.contains("D0Data"))
    {
        m_d0Data = QByteArray::fromBase64(coreData.value("D0Data").toByteArray());
    }
    else
    {
        /// Try to read data from the gateway itself
        m_server->readFromISF(0xD0, 0, D0_FILE_SIZE, m_d0Data);
    }

    m_radioPowerDown = false;

    m_heartbeatTimer = new QTimer(this);
    if(coreData.contains("HeartbeatInterval"))
    {
        m_heartbeatTimer->setInterval(coreData.value("HeartbeatInterval").toInt());
    }
    else
    {
        m_heartbeatTimer->setInterval(30000);   ///< 30 seconds
    }
    QObject::connect(m_heartbeatTimer, SIGNAL(timeout()), this, SLOT(sendHeartbeat()));
    QObject::connect(m_heartbeatTimer, SIGNAL(timeout()), this, SLOT(reportAPStatus()));
    QObject::connect(m_heartbeatTimer, SIGNAL(timeout()), this, SLOT(checkRadioOnOffTimes()));
    m_heartbeatTimer->start();

    m_watchdog = new QTimer(this);
    if(coreData.contains("WatchdogInterval"))
    {
        m_watchdog->setInterval(coreData.value("WatchdogInterval").toInt());
    }
    else
    {
        m_watchdog->setInterval(30000);   ///< 30 seconds
    }
    QObject::connect(m_watchdog, SIGNAL(timeout()), this, SLOT(watchdogTimeout()));
    m_watchdogTimeoutCount = 0;
    m_watchdog->start();

    /// No need to save the interval of this timer to disk, because we will get the interval value from the Action when needed anyway
    m_b2bMeasurementTimer = new QTimer(this);
    m_b2bMeasurementTimer->setInterval(6000);   ///< default value that is overridden when a StartRssiMeasurementAction is received from the backend
    QObject::connect(m_b2bMeasurementTimer, SIGNAL(timeout()), this, SLOT(sendB2BMeasurementDataToBackend()));
    m_b2bMeasurementTimer->setSingleShot(true);

    m_deviceVoltageBase = 4.0 / 0xFF;

    /// Write UID to gateway
    int i = 0;
    while(i < 10 && !m_server->setUID(m_apId.toULongLong(0, 16)))
    {
        Client::SleeperThread::msleep(10);
        i++;
    }
    if(i >= 10)
    {
        m_backend->postApEvent(Client::ErrorEvent, "Could not write UID to the gateway during startup", "");
#ifdef USE_UI
        emit rawOutput("Could not write UID to the gateway during startup");
#else
        qDebug() << "Could not write UID to the gateway during startup";
#endif
    }

    /// Write VID to gateway
    i = 0;
    while(i < 10 && !m_server->setVID(vid().toUShort(0, 16)))
    {
        Client::SleeperThread::msleep(10);
        i++;
    }
    if(i >= 10)
    {
        m_backend->postApEvent(Client::ErrorEvent, "Could not write VID to the gateway during startup", "");
#ifdef USE_UI
        emit rawOutput("Could not write VID to the gateway during startup");
#else
        qDebug() << "Could not write VID to the gateway during startup";
#endif
    }

    if(coreData.contains("RadioOnTime"))
    {
        m_radioOnTime = QTime::fromString(coreData.value("RadioOnTime").toString(), "hhmm");
    }

    if(coreData.contains("RadioOffTime"))
    {
        m_radioOffTime = QTime::fromString(coreData.value("RadioOffTime").toString(), "hhmm");
    }

    /// newActions must be called here instead of the base class constructor because newActions is pure virtual in the base class
    /// and since SC1_Core class isn't constructed yet ControllerCore can't call this class' newActions
    this->newActions(coreData.value("APActions"));

    sendHeartbeat();
}

void RtlsCore::backendResponseHandler(BackendRestConnection::RestRequestType requestType, QVariant responseData)
{
    /// Check the request type and handle the response accordingly
    switch(requestType)
    {
    case BackendRestConnection::PutGPSFix:
    case BackendRestConnection::PostRtls:
    case BackendRestConnection::PostBeaconRssiMeasurementResults:
    case BackendRestConnection::PutApStatus:
        /// Do nothing
        break;

    default:
        /// Call base class method
        ControllerCore::backendResponseHandler(requestType, responseData);
        break;
    }
}

void RtlsCore::newActions(const QVariant &actionsJSON)
{
    foreach(QVariant var, actionsJSON.toList())
    {
        /** @todo There is something funky in the JSON.
          * There is an "extra level" in the array that we receive so we have to jump through hoops a bit here to get the actual QVariant that we want
          * Figure out with Shahin how to fix this in the backend if possible.
          * @note No need to fix the JSON, the data format will be changed to BSON in the future and it will have a much better parser class(es) and everything */
        QVariant a = var.toMap().begin().value();

        QString targetID = a.toMap().value("TargetDeviceID").toString().toUpper();
        QString actionId = a.toMap().value("ActionSerialNumber").toString().toUpper();

        /// Check if target is this AP
        /// @todo Backend: In AP Actions "TargetDeviceID" should be same as "AccessPoint"!
//        if(targetID == m_apID)
        if(a.toMap().value("AccessPoint").toString() == m_apId)
        {
            bool newAction = true;
            foreach (Action *apAction, m_apActions)
            {
                /// Check if we already have this action in the list
                if(actionId == apAction->actionId())
                {
                    newAction = false;
                    /// Action was already in the list, start next loop iteration
                    /// Check if the Action is already done, if it is try to delete it from the backend
                    if(apAction->isDone())
                    {
                        m_backend->deleteAction(apAction->actionId());
                    }
#ifdef USE_UI
                    emit rawOutput("Error, Action already in the AP Actions list");
#else
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error, Action already in the AP Actions list";
#endif
                    break;
                }
            }
            if(!newAction) continue;

            /// Check if this is a proper accepted action for this type of AP and if it is then construct it
            if(a.toMap().value("ActionType").toInt() == Action::GetAPParametersActionType)
            {
                ApAction *action = new GetParametersAction(a.toMap());
                action->setBackendObjectPointer(m_backend);
                QObject::connect(action, SIGNAL(actionPaused(Action*)), this, SLOT(apActionPaused(Action*)));
                QObject::connect(action, SIGNAL(actionStopped(Action*)), this, SLOT(apActionStopped(Action*)));
                QObject::connect(action, SIGNAL(logEvent(Client::EventType,QString,QString)), m_backend, SLOT(postApEvent(Client::EventType,QString,QString)));
                QObject::connect(this,   SIGNAL(parametersReceived()), action, SLOT(parametersReceived()));
#ifdef USE_UI
                QObject::connect(action, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
#endif
                m_apActions.append(action);
            }
            else if(a.toMap().value("ActionType").toInt() == Action::APFirmwareActionType)
            {
                ClientAction *action = new ApFirmwareAction(a.toMap());
                /// Set interface objects
                action->setClientInterfaceObjects(NULL, m_client, m_server);
                /// Connect signals
                QObject::connect(action, SIGNAL(actionPaused(Action*)), this, SLOT(apActionPaused(Action*)));
                QObject::connect(action, SIGNAL(actionStopped(Action*)), this, SLOT(apActionStopped(Action*)));
                QObject::connect(action, SIGNAL(apFirmwareUpdated()), this, SLOT(shutDown()));
                QObject::connect(action, SIGNAL(logEvent(Client::EventType,QString,QString)), m_backend, SLOT(postApEvent(Client::EventType,QString,QString)));
#ifdef USE_UI
                QObject::connect(action, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
#endif
                m_apActions.append(action);
            }
            else if(a.toMap().value("ActionType").toInt() == Action::IsfbActionType)
            {
                IsfbAction *action = new IsfbAction(a.toMap());
                action->setClientInterfaceObjects(m_comm, m_client, m_server);
                QObject::connect(action, SIGNAL(actionPaused(Action*)), this, SLOT(apActionPaused(Action*)));
                QObject::connect(action, SIGNAL(actionStopped(Action*)), this, SLOT(apActionStopped(Action*)));
                QObject::connect(action, SIGNAL(logEvent(Client::EventType,QString,QString)), m_backend, SLOT(postApEvent(Client::EventType,QString,QString)));
#ifdef USE_UI
                QObject::connect(action, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
#endif
                m_apActions.append(action);


                /// If this was a write ISFB 0xD0 Action, then we need to store the data
//                if(a.toMap().value("FileId").toInt() == 0xD0)
                if(action->fileId() == 0xD0)
                {
                    m_d0Data.clear();
                    m_d0Data = action->payload();
                    emit gatewayParameters(m_d0Data);
                }
            }
            else if(a.toMap().value("ActionType").toInt() == Action::VpnActionType)
            {
                VpnAction *action = new VpnAction(a.toMap());
                QObject::connect(action, SIGNAL(actionPaused(Action*)), this, SLOT(apActionPaused(Action*)));
                QObject::connect(action, SIGNAL(actionStopped(Action*)), this, SLOT(apActionStopped(Action*)));
                QObject::connect(action, SIGNAL(logEvent(Client::EventType,QString,QString)), m_backend, SLOT(postApEvent(Client::EventType,QString,QString)));
                QObject::connect(this,   SIGNAL(vpnStatus(QString,bool,QString)), action, SLOT(vpnStateChanged(QString,bool,QString)));
#ifdef USE_UI
                QObject::connect(action, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
#endif
                /// Set custom timeout interval
                action->setTimeoutInterval(65000);
                m_apActions.append(action);
            }
            else if(a.toMap().value("ActionType").toInt() == Action::StartRssiMeasurementActionType)
            {
                /// Only allow one of these actions running or in the queue at the same time
                if(m_b2bMeasurementTimer->isActive()) continue;
                newAction = true;
                foreach(Action* a, m_apActions)
                {
                    if(a->type() == Action::StartRssiMeasurementActionType)
                    {
                        newAction = false;
                        break;
                    }
                }
                if(!newAction) continue;

                BeaconRssiMeasurementAction *action = new BeaconRssiMeasurementAction(a.toMap());
                action->setClientInterfaceObjects(m_comm, m_client, m_server);
                QObject::connect(action, SIGNAL(actionPaused(Action*)), this, SLOT(apActionPaused(Action*)));
                QObject::connect(action, SIGNAL(actionStopped(Action*)), this, SLOT(apActionStopped(Action*)));
                QObject::connect(action, SIGNAL(logEvent(Client::EventType,QString,QString)), m_backend, SLOT(postApEvent(Client::EventType,QString,QString)));
#ifdef USE_UI
                QObject::connect(action, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
#endif
//                /// Set custom timeout interval
//                action->setTimeoutInterval(6000);
                /// Get the measurement duration and set the timer interval
                int interval = action->duration();
                if(interval >= 0)   /// This should be something more than 0, it's not a sane value
                {
                    m_b2bMeasurementTimer->setInterval(interval + 1000); ///< The added 1000 msecs are for the flooding period (600ms) plus extra margin
                }
                m_apActions.append(action);
            }
            else if(a.toMap().value("ActionType").toInt() == Action::ResetAPActionType)
            {
                /// Try to delete the Action immediately and if the Request creation succeeds then reset the AP
                /// (If the deleteAction fails (too many requests) we just try this again when we Get Actions again)
                /// @note deleteAction will now always return true because if the requestQueue is full we just cache the request
                if(m_backend->deleteAction(actionId))
                {
                    /// Create the Action object even though it is an empty Action that isn't actually ever "run"
                    /// but we need it when when checking downloaded Action IDs earlier in this method
                    ResetApAction *action = new ResetApAction(a.toMap());
                    m_apActions.append(action); /// Add Action to Actions list
                    this->resetAp();
                }
                else continue;
            }
            else
            {
                /// ERROR, Unknown or unsupported Action. Delete it from the backend
                m_backend->deleteAction(actionId);
#ifdef USE_UI
                emit rawOutput("Error. Unknown or unsupported Action received from backend");
#else
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown or unsupported Action received from backend.";
#endif
                continue;
            }
        }
        else
        {
            /// ERROR, Unknown or unsupported Action. Delete it from the backend
            m_backend->deleteAction(actionId);
            /// No tag specific actions for this Controller type!
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. No tag specific actions supported by this Controller type!";
        }
    }
    /// Call action handler(?)
    this->actionHandler();
}

void RtlsCore::actionHandler()
{
    /// Check if there is already a running Action
    if(m_pendingAction == NULL)
    {
        foreach (Action *a, m_apActions)
        {
            /// Get the next undone action
            if(!a->isDone())
            {
                /// If the Action is a FirmwareAction we need to stop the D7CommStateMachine watchdog and read the file 0xD0 (if needed) so we can rewrite it after the reprogramming
                if(a->type() == Action::APFirmwareActionType)
                {
                    if(((ApFirmwareAction*)a)->firmwareType() == "Cc430")
                    {
                        /// Stop watchdog
                        /// @todo Restart the watchdog when done!
                        m_watchdog->stop();
                        int i = 0;
                        /// Check if there is stored data, if not then try to read the current data
                        if(m_d0Data.isEmpty())
                        {
                            while(!m_server->readFromISF(0xD0, 0, 0, m_d0Data) && ++i < 5)
                            {
    //                            Client::SleeperThread
                            }
                        }
                        /// Check if we have ok data for the 0xD0 file
                        if(i < 5 && m_d0Data.size() == D0_FILE_SIZE)
                        {
                            IsfbAction *action = new IsfbAction(QUuid::createUuid().toString(), m_apId, 0xD0, m_d0Data);
                            action->setClientInterfaceObjects(m_comm, m_client, m_server);
                            QObject::connect(action, SIGNAL(actionPaused(Action*)), this, SLOT(apActionPaused(Action*)));
                            QObject::connect(action, SIGNAL(actionStopped(Action*)), this, SLOT(apActionStopped(Action*)));
                            QObject::connect(action, SIGNAL(logEvent(Client::EventType,QString,QString)), m_backend, SLOT(postApEvent(Client::EventType,QString,QString)));
#ifdef USE_UI
                            QObject::connect(action, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
#endif
                            m_apActions.append(action);
                        }
                        else
                        {
#ifdef USE_UI
                            emit rawOutput("DEBUG: Failed to read ISFB file 0xD0");
#else
                            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Failed to read ISFB file 0xD0";
#endif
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
#ifdef USE_UI
        emit rawOutput("There already was a pending action, exiting actionHandler");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "There already was a pending action, exiting actionHandler";
#endif
    }
}


void RtlsCore::saveControllerData() const
{
#ifdef USE_UI
    emit rawOutput("Saving Controller data to disk");
#else
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Saving Controller data to disk";
#endif
    QVariantMap data;
    data.insert("Serialport", m_client->serialportName());
    data.insert("BackendRESTConnection", m_backend->toMap());
    data.insert("Core", this->toMap());
    QJson::Serializer ser;
#if defined(Q_WS_QWS)
    ser.setIndentMode(QJson::IndentFull);
#endif

    QFile file("controllerconf");
    if(!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
#ifdef USE_UI
        emit rawOutput("ERROR. Failed to open controllerconf-file to save program data");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to open controllerconf-file to save program data";
#endif
        return;
    }

    /// Send a heartbeat so that the hw watchdog won't (hopefully) trigger during the write
    /// @warning This is actually useless, the mpipe is closed already in the ControllerCore::shutDown method :(
    this->sendHeartbeat();

    file.write(ser.serialize(data));
    file.close();
}

QVariantMap RtlsCore::toMap() const
{
    QVariantMap map = ControllerCore::toMap();
    map.insert("CoreType", "Rtls");

    if(!m_d0Data.isEmpty())
    {
        map.insert("D0Data", m_d0Data.toBase64());
    }

    map.insert("HeartbeatInterval", m_heartbeatTimer->interval());
    map.insert("WatchdogInterval", m_watchdog->interval());

    /// Save the radio on/off times if they are valid
    if(m_radioOnTime.isValid() && m_radioOffTime.isValid())
    {
        map.insert("RadioOnTime", m_radioOnTime.toString("hhmm"));
        map.insert("RadioOffTime", m_radioOffTime.toString("hhmm"));
    }

    return map;
}


void RtlsCore::messageHandler(const MPipeMessage &receivedMsg)
{
    /// Set radiopowerdown variable to false
    m_radioPowerDown = false;
    /// Call base class handler first
    ControllerCore::messageHandler(receivedMsg);

    /// Check if this was an announcement of file message
    if(receivedMsg.directiveId() == ALP::DirID_Response && receivedMsg.directiveCmd() == ALP::DirCMD_AnnouncementOfFile)
    {
        const MPipe_AnnouncementOfFile *aof = static_cast<const MPipe_AnnouncementOfFile *>(&receivedMsg);
        /// Get sender id
        QString senderId = aof->getSenderId();
        qint8 aofRssi  = aof->getRSSI();
        /// Get AoF data
        QByteArray aofData;
        quint8     fileId;
        quint8     offset;
        if(!aof->getPayloadData(fileId, offset, aofData))
        {
            /// Failed to extract AoF data from message (erroneous message?). Ignore message
#ifdef USE_UI
            emit rawOutput("Erroneous Announcement of file message received from ID: " + senderId + " Ignoring");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Erroneous Announcement of file message received from ID:" << senderId << "Ignoring";
#endif
            return;
        }
        /// Check the file ID
        if(fileId == 0xC2)
        {
            if(aofData.length() < 2)
            {
                /// Not enough data in the aof message
#ifdef USE_UI
                emit rawOutput("Not enough data in the Beacon aof message received from beacon VID: " + senderId + " Ignoring");
#else
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Not enough data in the Beacon aof message received from beacon VID:" << senderId << "Ignoring";
#endif
                return;
            }
            /// Reset watchdog
            m_watchdog->start();
            m_watchdogTimeoutCount = 0;

            /// Parse the beacon data from the message
            double beaconVoltage = quint8(aofData.at(0)) * m_deviceVoltageBase;
            quint8 flags        = quint8(aofData.at(1));

            QVariantMap beaconMap;
            beaconMap.insert("DeviceId", senderId);
            beaconMap.insert("RSSI", aofRssi);
            beaconMap.insert("Voltage", beaconVoltage);

            /// Check flags
            if(!(flags & 0x01)) ///< Check for measurement mode flag
            {
                /// Measurement mode off
                /// Check if there already is data from this beacon in the map
                foreach(QVariant map, m_rtlsDataList)
                {
                    if(map.toMap().value("DeviceId") == senderId)
                    {
                        /// A beacon send its data twice, ignore
#ifdef USE_UI
                        emit rawOutput("Beacon " + senderId + " sent its data twice. Ignoring");
#else
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Beacon" << senderId << "sent its data twice. Ignoring";
#endif
                        return;
                    }
                }
    //            /// Remove parsed bytes from the array to make the parsing of the tag data a bit easier
    //            aofData = aofData.right(aofData.length() - 2);

                /// Parse the (possible) tag data from the message
                int tagRowCount = (aofData.length() - 2) / 3;

                QVariantList tagList;
                if(tagRowCount)
                {
                    tagList = parseRssiList(aofData.data() + 2, tagRowCount);
                }

                beaconMap.insert("Tags", tagList);

                m_rtlsDataList.append(beaconMap);
            }
            else    ///< Measurement mode on
            {
                /// Check if there already is data from this beacon in the map
                foreach(QVariant map, m_b2bMeasurementData)
                {
                    if(map.toMap().value("DeviceId") == senderId)
                    {
                        /// A beacon send its data twice, ignore
#ifdef USE_UI
                        emit rawOutput("Beacon " + senderId + " sent its measurement data twice. Ignoring");
#else
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Beacon" << senderId << "sent its data twice. Ignoring";
#endif
                        return;
                    }
                }
                /// Start the measurement timer if not yet running
                if(!m_b2bMeasurementTimer->isActive())
                {
                    m_b2bMeasurementTimer->start();
                }
                QVariantList beaconList;
                int rowCount = (aofData.length() - 2) / 4;
                int offset = 4;

                char *beaconData = aofData.data() + 2;
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Beacon to Beacon measurement msg received from Beacon:" << senderId;
                for(int i = 0; i < rowCount; i++)
                {
                    QVariantMap map;
                    QString beaconVid = QByteArray(beaconData + (i * offset), 2).toHex().toUpper();
                    while(beaconVid.size() < 4) beaconVid.prepend('0');
                    qint8 beaconRssi  = beaconData[2 + (i * offset)];

                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Beacon VID:" << beaconVid << "Beacon to Beacon RSSI:" << beaconRssi;
                    map.insert("BeaconId", beaconVid);
                    map.insert("BeaconToBeaconRSSI", beaconRssi);
                    beaconList.append(map);
                }
                beaconMap.insert("Beacons", beaconList);

                m_b2bMeasurementData.append(beaconMap);
            }
        }
        else
        {
            /// Unknown or unsupported ISF file received. Ignore.
#ifdef USE_UI
            emit rawOutput("WARNING: Unknown/unsupported AnnouncementOfFile message received from tag: " + senderId + " File ID: 0x" + QString::number(fileId, 16));
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: Unknown/unsupported AnnouncementOfFile message received from tag:" << senderId << " File ID:" << fileId;
#endif
        }
    }
    /// Check if this was a LogISF message
    else if(receivedMsg.directiveId() == ALP::DirID_Agaidi && receivedMsg.directiveCmd() == ALP::DirCMD_LogISF)
    {
        const MPipe_Agaidi_LogISFFile *logISF = static_cast<const MPipe_Agaidi_LogISFFile *>(&receivedMsg);

        /// Check if this is the tag rssi list file from the AP
        if(logISF->isfId() == 0xC2 && logISF->offset() == 0)
        {
            QByteArray data = logISF->fileData();

            /// Parse the (possible) tag data from the message
            int tagRowCount = (data.length() - 2) / 4;

            QVariantMap apMap;
            apMap.insert("DeviceId", vid());    ///< @todo Should we use UID here?
            //apMap.insert("UnixTime", QDateTime::currentMSecsSinceEpoch() / 1000);

//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Beacon collection msg received from AP";

            QVariantList tagList;
            if(tagRowCount)
            {
                tagList = parseApRssiList(data.data() + 2, tagRowCount);
            }
#ifdef USE_UI
            /// Get status info
            QList<Beacon*> heardBeaconsList;
            foreach(QVariant bcon, m_rtlsDataList)
            {
                /// Only add VIDs that are proper length (4 chars)
                if(bcon.toMap().value("DeviceId").toString().length() == 4)
                {
                    heardBeaconsList.append(new Beacon(bcon.toMap().value("DeviceId").toString(),
                                                       bcon.toMap().value("RSSI").toInt(),
                                                       bcon.toMap().value("Tags").toList().size()));
                }
                else
                {
                    emit rawOutput("RtlsCore error: Beacon VID with an incorrect size detected in the m_rtlsDataList. Erroneous VID: "
                                   + bcon.toMap().value("DeviceId").toString());
                }
            }

            /// Send status to the UI
            emit status(heardBeaconsList, tagList.size());
            /// Delete all of the Beacon objects left in the list
            qDeleteAll(heardBeaconsList);
#endif
            /// Add parsed taglist to the AP map if it's not empty
            if(!tagList.isEmpty())
            {
                apMap.insert("Tags", tagList);
                m_rtlsDataList.append(apMap);
            }
            /// If there is any gathered data, send it to backend and clear the list
            if(!m_rtlsDataList.isEmpty())
            {
                /// Reset watchdog
                m_watchdog->start();
                m_watchdogTimeoutCount = 0;

                m_backend->postRtls(m_rtlsDataList);
                m_rtlsDataList.clear();
            }
        }
    }
    else if(receivedMsg.directiveId() != ALP::DirID_Logger)
    {
#ifdef USE_UI
        emit rawOutput("WARNING: Unknown/unsupported MPipe message received from Gateway, dirID: " + QString::number(receivedMsg.directiveId(), 16) + " DirCMD: " + QString::number(receivedMsg.directiveCmd(),16));
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: Unknown/unsupported MPipe message received from Gateway, dirID:" << receivedMsg.directiveId() << " DirCMD:" << receivedMsg.directiveCmd();
#endif
    }
}

QVariantList RtlsCore::parseApRssiList(const char* data, int rowCount)
{
    QVariantList list;
    int offset = 4;
    for(int i = 0; i < rowCount; i++)
    {
        QVariantMap map;
        QString tagVid     = QByteArray(data + (i * offset), 2).toHex().toUpper();
        while(tagVid.size() < 4) tagVid.prepend('0');
        qint8 tagToBRssi   = data[2 + (i * offset)];
//        qint8 apToTagRssi  = data[4 + (i * offset)];
        quint8 tagRawVoltage  = quint8(data[3 + (i * offset)]);
        bool tagStationary = tagRawVoltage & 0x01;
        tagRawVoltage = tagRawVoltage & 0xFE;   /// set 0 bit to 0 for voltage calculation
        double tagVoltage = tagRawVoltage * m_deviceVoltageBase;

//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Tag VID:" << tagVid << "Tag to Beacon RSSI:" << tagToBRssi;
        map.insert("TagId", tagVid);
//        map.insert("ApToTagRSSI", 0);
        map.insert("TagToBeaconRSSI", tagToBRssi);
        map.insert("TagVoltage", tagVoltage);
        map.insert("TagStationary", tagStationary);

        list.append(map);
    }
    return list;
}

QVariantList RtlsCore::parseRssiList(const char* data, int rowCount)
{
    QVariantList list;
    int offset = 3;
    for(int i = 0; i < rowCount; i++)
    {
        QVariantMap map;
        QString tagVid     = QByteArray(data + (i * offset), 2).toHex().toUpper();
        while(tagVid.size() < 4) tagVid.prepend('0');
        qint8 tagToBRssi   = data[2 + (i * offset)];
//        quint8 tagRawVoltage  = quint8(data[3 + (i * offset)]);
//        bool tagStationary = tagRawVoltage & 0x01;
//        tagRawVoltage = tagRawVoltage & 0xFE;   /// set 0 bit to 0 for voltage calculation
//        double tagVoltage = tagRawVoltage * m_deviceVoltageBase;

        map.insert("TagId", tagVid);
        map.insert("TagToBeaconRSSI", tagToBRssi);
//        map.insert("TagVoltage", tagVoltage);
//        map.insert("TagStationary", tagStationary);

        list.append(map);
    }
    return list;
}

bool RtlsCore::setParameters(const QVariantMap &parameters)
{
    bool settingsChanged = ControllerCore::setParameters(parameters);

    if(parameters.contains("RtlsParameters"))
    {
//        QVariantMap rtlsParams = parameters.value("RtlsParameters").toMap();
    }

    if(parameters.contains("LocationingStartTime"))
    {
        QString temp = parameters.value("LocationingStartTime").toString();
        if(temp.length() == 4)  ///< Check for correct string length
        {
            /// Convert possible 2400 to 0000
            if(temp.left(2) == "24") temp = "00" + temp.right(2);
            m_radioOnTime = QTime::fromString(temp, "hhmm");
            settingsChanged = true;
        }
    }

    if(parameters.contains("LocationingStopTime"))
    {
        QString temp = parameters.value("LocationingStopTime").toString();
        if(temp.length() == 4)  ///< Check for correct string length
        {
            /// Convert possible 2400 to 0000
            if(temp.left(2) == "24") temp = "00" + temp.right(2);
            m_radioOffTime = QTime::fromString(temp, "hhmm");
            settingsChanged = true;
        }
    }

    if(settingsChanged)
    {
        emit gatewayParameters(m_d0Data);
        m_backupTimer->start(); /// Restart timer
        this->saveControllerData();
    }

    return settingsChanged;
}

void RtlsCore::sendHeartbeat() const
{
    /// Send ACK as a heartbeat message
    MPipe_ACK ack(true);
    bool ok;
    int i = 0;
    m_client->reserveMPipe(this, 500, ok);

    if(ok)
    {
        while(++i < 10 && !m_client->sendMessage(this, ack))
        {
#ifdef USE_UI
            emit rawOutput("WARNING: Could not send the hearbeat message to MPipe, retrying");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: Could not send the hearbeat message to MPipe, retrying";
#endif
        }
        if(i < 10)
        {
#ifdef USE_UI
            emit rawOutput("DEBUG: Heartbeat message sent to MPipe");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Heartbeat message sent to MPipe";
#endif
        }
        else
        {
#ifdef USE_UI
            emit rawOutput("ERROR: Failed to send the hearbeat message to MPipe");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Failed to send the hearbeat message to MPipe";
#endif
            system("logger ERROR: Failed to send the hearbeat message to MPipe");
        }
        m_client->releaseMPipe(this);
    }
    else
    {
#ifdef USE_UI
        emit rawOutput("ERROR: Could not reserve MPipe to send the hearbeat message");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Could not reserve MPipe to send the hearbeat message";
#endif
        system("logger ERROR: Could not reserve MPipe to send the hearbeat message");
    }
}

void RtlsCore::watchdogTimeout()
{
//    /// @test DON'T DO ANYTHING WHILE TESTING!
//    return;

    m_watchdogTimeoutCount++;
    if(m_watchdogTimeoutCount == 1)
    {
        m_backend->postApEvent(Client::ErrorEvent, "Resetting the CC430", "No communication messages received from the MPipe for 20 seconds");
        m_client->reset();
    }
    else if(m_watchdogTimeoutCount >= 2)
    {
        /// Reset timeout counter
        m_watchdogTimeoutCount = 0;
        m_backend->postApEvent(Client::ErrorEvent, "Reprogramming the CC430", "CC430 unresponsive even after reset.");

        /// Stop watchdog
        m_watchdog->stop();
        int i = 0;
        /// Check if there is stored data, if not then try to read the current data
        if(m_d0Data.isEmpty())
        {
            while(!m_server->readFromISF(0xD0, 0, 0, m_d0Data) && ++i < 5)
            {
//                            Client::SleeperThread
            }
        }
        /// Check if we have ok data for the 0xD0 file
        if(i < 5 && m_d0Data.size() == D0_FILE_SIZE)
        {
            IsfbAction *action = new IsfbAction(QUuid::createUuid().toString(), m_apId, 0xD0, m_d0Data);
            action->setClientInterfaceObjects(m_comm, m_client, m_server);
            QObject::connect(action, SIGNAL(actionPaused(Action*)), this, SLOT(apActionPaused(Action*)));
            QObject::connect(action, SIGNAL(actionStopped(Action*)), this, SLOT(apActionStopped(Action*)));
            QObject::connect(action, SIGNAL(logEvent(Client::EventType,QString,QString)), m_backend, SLOT(postApEvent(Client::EventType,QString,QString)));
#ifdef USE_UI
            QObject::connect(action, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
#endif

            m_apActions.append(action);
        }
        else
        {
#ifdef USE_UI
            emit rawOutput("DEBUG: Failed to read ISFB file 0xD0");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Failed to read ISFB file 0xD0";
#endif
        }

        /// Reprogram the CC430
        m_client->closeSerialport();
        QString arguments = "./CC430Programmer -f CC430FW -s ";
        arguments.append(m_client->serialportName());
#ifdef Q_WS_QWS
//#if CONTROLLER_LOGIC == CL_P2D
        //arguments.append("/dev/ttySP1 -e");
//#else
        //arguments.append("/dev/ttyO0 -e");
//#endif
        arguments.append(" -e");
#else
        //arguments.append("/dev/ttyUSB0 -d");
        arguments.append(" -d");
#endif

        QProcess *programmer = new QProcess();
        int retval = 0;
        i = 0;
        QProcess::ExitStatus status = QProcess::NormalExit;
        do
        {
            programmer->start(arguments);
#ifdef USE_UI
            emit rawOutput("CC430 firmware reprogramming started");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware reprogramming started";
#endif
            /// @todo make the updating asynchronous by connecting QProcess finished to a new APFirmwareAction callback and then checking the exitcode there!
            if(!programmer->waitForFinished(100000))
            {
#ifdef USE_UI
                emit rawOutput("CC430 firmware reprogramming timed out");
#else
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware reprogramming timed out";
#endif
                /// Programmer hanged, call terminate
                programmer->terminate();
                if(!programmer->waitForFinished(5000))
                {
                    /// Still no response, call kill
                    programmer->kill();
                }
            }
            /// Check program output
            retval = programmer->exitCode();
            status = programmer->exitStatus();
        } while(((retval != 0) || (status != QProcess::NormalExit)) && (++i < 5));  ///< Check if the program exited normally, or if we have tried enough times

        delete programmer;

        /// Check if the update was successful
        if(retval == 0 && status == QProcess::NormalExit)
        {
#ifdef USE_UI
            emit rawOutput("CC430 firmware reprogramming successful");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware reprogramming successful";
#endif
            m_backend->postApEvent(Client::ErrorEvent, "CC430 firmware reprogramming successful", "");
        }
        else
        {
#ifdef USE_UI
            emit rawOutput("CC430 firmware reprogramming failed");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware reprogramming failed";
#endif
            m_backend->postApEvent(Client::ErrorEvent, "FATAL ERROR. No firmware in CC430", "CC430 reprogramming failed");
        }
        /// Reconnect MPipe connection
        m_client->openSerialport();

        /// Wait for a while so the uC boots up
        /// @todo Wait for the "START" logger message that the uC sends after it has booted up
        Client::SleeperThread::msleep(4000);

        /// Write UID to gateway
        i = 0;
        while(i < 10 && !m_server->setUID(m_apId.toULongLong(0, 16)))
        {
            Client::SleeperThread::msleep(10);
            i++;
        }
        if(i >= 10)
        {
            m_backend->postApEvent(Client::ErrorEvent, "Could not write UID to the gateway after CC430 reprogramming", "");
        }

        /// Write VID to gateway
        i = 0;
        while(i < 10 && !m_server->setVID(vid().toUShort(0, 16)))
        {
            Client::SleeperThread::msleep(10);
            i++;
        }
        if(i >= 10)
        {
            m_backend->postApEvent(Client::ErrorEvent, "Could not write VID to the gateway after CC430 reprogramming", "");
        }

        /// Restart watchdog
        m_watchdog->start();
    }
}

void RtlsCore::apActionStopped(Action *action)
{
    /// We have to (re)start the watchdog if the action was a CC430 Firmware Action
    if(Q_LIKELY(m_pendingAction) && Q_LIKELY(m_pendingAction == action) && m_pendingAction->type() == Action::APFirmwareActionType)
    {
        if(qobject_cast<ApFirmwareAction* >(m_pendingAction)->firmwareType() == "Cc430")
        {
            /// (Re)start watchdog
            m_watchdog->start();
            m_watchdogTimeoutCount = 0;
        }
    }
    else
    {
        /// The done Action was not the m_pendingAction. This should never happen, but we do this just in case.
        foreach(Action *a, m_apActions)
        {
            if(a == action && m_pendingAction->type() == Action::APFirmwareActionType)
            {
                if(qobject_cast<ApFirmwareAction* >(a)->firmwareType() == "Cc430")
                {
                    /// (Re)start watchdog
                    m_watchdog->start();
                    m_watchdogTimeoutCount = 0;
                }
            }
        }
    }

    /// Call base class method
    ControllerCore::apActionStopped(action);
}


bool RtlsCore::reportAPStatus()
{
    /// Send extra AP status data to backend periodically
    if(++m_backendStatusCounter >= 30)
    {
        QString status = "Currently pending requests: " + QString::number(m_backend->pendingRequestCount());
        status += ", Request cache size: " + QString::number(m_backend->cacheSize()) + " files";
        status += ", Action list size: " + QString::number(m_apActions.size());

        m_backend->postApEvent(Client::NormalEvent, "AP extra status", status);

        m_backendStatusCounter = 0;
    }

    /// Check vpn connection status
    checkForVpnConnection();

    QVariantMap status;
    if(m_vpnConnected)
    {
        status.insert("VPNStatus", "Connected");
        status.insert("VirtualIPAddress", m_vpnIp);
    }
    else
    {
        status.insert("VPNStatus", "Disconnected");
    }

    status.insert("AccessPointId", m_apId);
    /// Create a new request
    return m_backend->putApStatus(status);
}

bool RtlsCore::sendB2BMeasurementDataToBackend()
{
    if(!m_b2bMeasurementData.isEmpty())
    {
//        if(m_backend->postB2BMeasurementResults(m_b2bMeasurementData))
//        {
//            m_b2bMeasurementData.clear();
//            return true;
//        }
//        return false;

        m_backend->postBeaconRssiMeasurementResults(m_b2bMeasurementData);
        m_b2bMeasurementData.clear();
        return true;
    }
    return false;
}

void RtlsCore::checkRadioOnOffTimes()
{
    /// Check current radio state
    if(m_radioPowerDown)
    {
        /// Check if the radioOnTime is valid
        if(m_radioOnTime.isValid())
        {
            /// This is the "normal" situation where the radio is on during the day and is turned off for the night
            if(m_radioOnTime < m_radioOffTime)
            {
                /// If the On-time has passed but not the Off-time we reset the radio to restart it
                if(m_radioOnTime < QTime::currentTime() && QTime::currentTime() < m_radioOffTime)
                {
                    m_backend->postApEvent(Client::NormalEvent, "RadioOnTime has passed", "Turning on the gateway");
                    m_client->reset();
                    /// We also restart the watchdog and set the state variable to false
                    m_watchdog->start();
                    m_radioPowerDown = false;
                }
            }
            /// Check if the off time is past midnight (i.e. If the radio should be on during the night and off during the day)
            else if(m_radioOffTime < m_radioOnTime)
            {
                /// If the On-time has passed we reset the radio to restart it
                if(m_radioOnTime < QTime::currentTime())
                {
                    m_backend->postApEvent(Client::NormalEvent, "RadioOnTime has passed", "Turning on the gateway");
                    m_client->reset();
                    /// We also restart the watchdog and set the state variable to false
                    m_watchdog->start();
                    m_radioPowerDown = false;
                }
            }
            else    ///< If the times are the same the radio should never be turned off
            {
                m_backend->postApEvent(Client::NormalEvent, "Gateway was turned off because the RadioOnTime and RadioOffTime are the same", "Turning on the gateway");
                /// Turn on the radio
                m_client->reset();
                /// We also restart the watchdog and set the state variable to false
                m_watchdog->start();
                m_radioPowerDown = false;
            }
        }
        else
        {
            /// If the radio is off and the OnTime is invalid we must restart the radio
            m_backend->postApEvent(Client::ErrorEvent, "Gateway was turned on because the RadioOnTime was invalid", "Turning on the gateway");
            /// @todo Should we check for the validity of the off-time as well?
            m_client->reset();
            /// We also restart the watchdog and set the state variable to false
            m_watchdog->start();
            m_radioPowerDown = false;
        }
    }
    else
    {
        /// Check if the radioOffTime is valid
        if(m_radioOffTime.isValid())
        {
            /// This is the "normal" situation where the radio is on during the day and is turned off for the night
            if(m_radioOnTime < m_radioOffTime)
            {
                ///  If the off time has passed or if the on-time has NOT passed we shut down the radio
                if(m_radioOffTime < QTime::currentTime() || QTime::currentTime() < m_radioOnTime)
                {
                    m_backend->postApEvent(Client::NormalEvent, "RadioOffTime has passed", "Turning off the gateway");
                    /// Stop the watchdog, turn off the radio and set the state variable to true
                    m_watchdog->stop();
                    m_client->turnOff();
                    m_radioPowerDown = true;
                }
            }
            /// Check if the off time is past midnight (i.e. If the radio should be on during the night and off during the day)
            else if(m_radioOffTime < m_radioOnTime)
            {
                /// If the Off-time has passed but not the On-time we reset the radio to restart it
                if(m_radioOffTime < QTime::currentTime() && QTime::currentTime() < m_radioOnTime)
                {
                    m_backend->postApEvent(Client::NormalEvent, "RadioOffTime has passed", "Turning off the gateway");
                    /// Stop the watchdog, turn off the radio and set the state variable to true
                    m_watchdog->stop();
                    m_client->turnOff();
                    m_radioPowerDown = true;
                }
            }
        }
    }
}
