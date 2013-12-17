#include "controllercore.h"

ControllerCore::ControllerCore(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                               DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend, QString apId, QObject *parent) :
    QObject(parent)
{
    m_comm              = comm;
    m_endpoint          = endpoint;
    m_client            = client;
    m_server            = server;
    m_display           = disp;
    m_backend           = backend;
    m_backend->setbackendQueryIntervalPointer(&m_actionQueryInterval);

    m_lastActionQuery   = QDateTime::currentDateTimeUtc();

    m_apId          = apId;

    m_backend->setApId(m_apId);

    m_defaultSyncTrainLength = 112;

    m_vpnConnected = false;

    /// Inform the backend that the software has started + current AP status data
    /// @todo Somehow get the reason of the (re)start
    m_backend->postApEvent(Client::NormalEvent, "AP Controller software has started", "No data to load from disk, running with default settings");

    /// Query the backend for AP parameters
    m_backend->getAp();

    m_actionQueryInterval = 5000;
    m_actionQueryTimer         = new QTimer(this);
    QObject::connect(m_actionQueryTimer, SIGNAL(timeout()), this, SLOT(queryBackend()));
    m_actionQueryTimer->setInterval(m_actionQueryInterval);
//    queryBackend();
    m_actionQueryTimer->start();

//    m_backupTimerInterval = 86400000; /// 24 hours
    m_backupTimerInterval = 3600000; /// 1 hour
    m_backupTimer         = new QTimer(this);
    QObject::connect(m_backupTimer, SIGNAL(timeout()), this, SLOT(saveControllerData()));
    m_backupTimer->setInterval(m_backupTimerInterval);
    m_backupTimer->start();
}



ControllerCore::ControllerCore(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend,
                               const QVariantMap data, QObject *parent) :
    QObject(parent)
{
    m_comm      = comm;
    m_endpoint  = endpoint;
    m_client    = client;
    m_server    = server;
    m_display   = disp;
    m_backend   = backend;
    m_backend->setbackendQueryIntervalPointer(&m_actionQueryInterval);

    m_lastActionQuery   = QDateTime::currentDateTimeUtc();

    if(data.contains("APID"))
    {
        m_apId = data.value("APID").toString();
    }
    else
    {
        /// Try to read APID from gateway ISFB 0x01
        bool ok;
        m_apId = QString::number(m_server->UID(ok), 16).toUpper();
        if(ok && m_apId.length() < 16)
        {
            /// @note This default value is used only because of testing purposes. It should be removed in the final version!
            m_apId = "00000000000000A1";
            /// The Controller cannot operate properly without a proper AP ID so we call qFatal here
    //        /// @todo maybe we should save the APID in a separate conf file as well, or keep the original conf file somewhere safe?
    //        qFatal("ERROR, no APID found in controllerconf-file and couldn't read the ID from the gateway memory");
        }
    }

    m_backend->setApId(m_apId);


    if(data.contains("ActionQueryInterval"))
    {
        m_actionQueryInterval = data.value("ActionQueryInterval").toInt() * 1000;
    }
    else if(data.contains("BackendQueryInterval"))
    {
        m_actionQueryInterval = data.value("BackendQueryInterval").toInt() * 1000;
    }
    else
    {
#ifdef USE_UI
        emit rawOutput("WARNING: \"ActionQueryInterval\" parameter not found in the parameter file, using default value");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: \"ActionQueryInterval\" parameter not found in the parameter file, using default value";
#endif
        m_actionQueryInterval = 5000;
    }



    if(data.contains("SyncTrainLength"))
    {
        m_defaultSyncTrainLength = data.value("SyncTrainLength").toInt();
    }
    else
    {
#ifdef USE_UI
        emit rawOutput("WARNING: \"SyncTrainLength\" parameter not found in the parameter file, using default value");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: \"SyncTrainLength\" parameter not found in the parameter file, using default value";
#endif
        m_defaultSyncTrainLength = 112;
    }

    if(data.contains("VpnAddress") && !data.value("VpnAddress").toString().isEmpty())
    {
        m_vpnServerAddress = data.value("VpnAddress").toString();
    }
    else
    {
        /// @todo Read the server address from the client.conf file(?)
#ifdef USE_UI
        emit rawOutput("WARNING: \"VpnAddress\" parameter not found in the parameter file, value not set");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: \"VpnAddress\" parameter not found in the parameter file, value not set";
#endif
    }
    m_vpnConnected = false;

    /// Inform the backend that the software has started + current AP status data
    /// @todo Somehow get the reason of the (re)start
//    QString status = "Currently pending requests: " + QString::number(m_backend->pendingRequestCount());
//    status += ", Request cache size: " + QString::number(m_backend->cacheSize()) + " files";
//    status += ", Action list size: " + QString::number(m_apActions.size());
//    m_backend->postApEvent(Client::NormalEvent, "AP Controller software has started", status);
    m_backend->postApEvent(Client::NormalEvent, "AP Controller software has started", "Data loaded from the disk");

    /// Query the backend for AP parameters
    m_backend->getAp();

    m_actionQueryTimer      = new QTimer(this);
    QObject::connect(m_actionQueryTimer, SIGNAL(timeout()), this, SLOT(queryBackend()));
    m_actionQueryTimer->setInterval(m_actionQueryInterval);
//    queryBackend();
    m_actionQueryTimer->start();

//    m_backupTimerInterval = 86400000; /// 24 hours
    m_backupTimerInterval = 3600000; /// 1 hour
    m_backupTimer         = new QTimer(this);
    QObject::connect(m_backupTimer, SIGNAL(timeout()), this, SLOT(saveControllerData()));
    m_backupTimer->setInterval(m_backupTimerInterval);
    m_backupTimer->start();
}

void ControllerCore::backendResponseHandler(BackendRestConnection::RestRequestType requestType, QVariant responseData)
{
    /// Check the request type and handle the response accordingly
    switch(requestType)
    {
    case BackendRestConnection::GetAPActions:
    case BackendRestConnection::GetAllAPActions:
        this->newActions(responseData);
        emit actionsReceived();
        break;

    case BackendRestConnection::DeleteAPAction:
        this->actionDeletedFromBackend(responseData.toString());
        break;

    case BackendRestConnection::GetAp:
        this->setParameters(responseData.toMap().value("Parameters").toMap());
        emit parametersReceived();
        break;

    case BackendRestConnection::PostApEvent:
    case BackendRestConnection::PostTagEvent:
        /// Do nothing
        break;

    default:
#ifdef USE_UI
        emit rawOutput("ERROR: Received a response to an unknown/unsupported RestRequest: " + QString::number(static_cast<int>(requestType)));
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Received a response to an unknown/unsupported RestRequest:" << static_cast<int>(requestType);
#endif
        break;
    }
}



void ControllerCore::messageHandler(const MPipeMessage &receivedMsg)
{
    if(receivedMsg.directiveId() == ALP::DirID_Logger)
    {
        /// Temporary fix to parse the actual log string from the message
        /// @todo Create separate Logger Message classes for different Logger messages
        if(receivedMsg.directiveCmd() == 2)
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Received a logger message: " << QString(receivedMsg.payload());
            m_backend->postApEvent(Client::ErrorEvent, "Received a logger message from gateway", QString(receivedMsg.payload()));
        }
        else if(receivedMsg.directiveCmd() == ALP::DirCMD_LogApEvent)
        {
            MPipe_Logger_APEvent *apEventMsg = (MPipe_Logger_APEvent*)&receivedMsg;

            Client::EventType eventType = apEventMsg->eventType();
            quint32 eventCode = apEventMsg->eventCode();
            QString message = apEventMsg->message();

#ifdef USE_UI
            emit rawOutput("Received an Log AP Event message: " + message + " Details: " + (QString("0x") + QString::number(eventCode, 16)));
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Received an Log AP Event message: " << message << " Details: " << (QString("0x") + QString::number(eventCode, 16));
#endif
            m_backend->postApEvent(eventType, message, "Event code: 0x" + QString::number(eventCode, 16));
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Received a logger message: " << receivedMsg.payload();
            m_backend->postApEvent(Client::ErrorEvent, "Received a logger message from gateway", QString(receivedMsg.payload()));
        }
    }
}

void ControllerCore::actionDeletedFromBackend(const QString &actionID)
{
    /// This apparently was not a Tag action, search AP Actions
    this->removeDoneAPAction(actionID);
}

void ControllerCore::apActionStopped(Action *action)
{
    /// Reset m_pendingAction
    /// @todo What if the Actions don't match?! :O
    if(m_pendingAction && m_pendingAction == action) m_pendingAction = NULL;

    /// Local Actions should be deleted immediately
    if(action->isLocal())
    {
        if(!this->removeDoneAPAction(action))
        {
            /// There was something wrong when removing the Action, delete it manually (is this safe??)
//            delete action;
        }
    }
    else
    {
        m_backend->deleteAction(action->actionId());
    }
    /// Run next Action
    this->actionHandler();
}

void ControllerCore::apActionPaused(Action *action)
{
    /// Rerun if m_pendingAction
    /// @todo Is this OK? Do we want to rerun the action always?
    /// @todo What if the Actions don't match?! :O
    if(m_pendingAction && m_pendingAction == action) 
    {
        m_pendingAction->run();
    }
}

void ControllerCore::actionHandler()
{
    /// Check if there is already a running Action
    if(m_pendingAction == NULL)
    {
        foreach (Action *a, m_apActions)
        {
            /// Get the next undone action
            if(!a->isDone())
            {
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

bool ControllerCore::removeDoneAPAction(Action *action)
{
    if(m_apActions.isEmpty()) return false; /// Can this even happen? If we have a pointer there _should_ be something in the list as well?
    if(!action->isDone()) return false;
    else
    {
        /// Find the right Action object in the queue
        for(int i = 0; i < m_apActions.count(); i++)
        {
            if(m_apActions.at(i) == action)
            {
                /// Action found, check if it is actually done (should always be?), then remove & delete it
                if(m_apActions.at(i)->isDone())
                {
                    delete m_apActions.takeAt(i);
                    return true;
                }
                else
                {
#ifdef USE_UI
                    emit rawOutput("Tried to delete an Action that was not done!");
#else
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tried to delete an Action that was not done!";
#endif
                    return false;
                }
            }
        }
    }
    /// Action not found
    return false;
}

bool ControllerCore::removeDoneAPAction(const QString &actionId)
{
    if(m_apActions.isEmpty()) return true; /// or false?
    else
    {
        /// Find the right Action object in the queue
        for(int i = 0; i < m_apActions.count(); i++)
        {
            if(m_apActions.at(i)->actionId() == actionId)
            {
                /// Action found, check if it is actually done (should always be?), then remove & delete it
                if(m_apActions.at(i)->isDone())
                {
                    delete m_apActions.takeAt(i);
                    return true;
                }
                else
                {
#ifdef USE_UI
                    emit rawOutput("Tried to delete an Action that was not done!");
#else
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tried to delete an Action that was not done!";
#endif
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
    /// Check if have not made any action queries in 10 minutes, if not then do it even if we have Actions
    if(m_lastActionQuery.addSecs(600) < QDateTime::currentDateTimeUtc())
    {
#ifdef USE_UI
        emit rawOutput("WARNING: No getActions queries made for 10 minutes");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: No getActions queries made for 10 minutes.";
#endif
    }
    else
    {
        /// Check there are Non-local Actions. If so don't get new ones.
        foreach(Action *action, m_apActions)
        {
            if(!action->isLocal())
            {
#ifdef USE_UI
                emit rawOutput("DEBUG: Non-local AP Action(s) found. Not querying for more Actions");
#else
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Non-local AP Action(s) found. Not querying for more Actions.";
#endif
                /// Call actionHandler (?)
                this->actionHandler();
                return;
            }
        }
    }

    if(m_backend->getAllActions())
    {
        m_lastActionQuery = QDateTime::currentDateTimeUtc();
    }
}

bool ControllerCore::setParameters(const QVariantMap &parameters)
{
    /// @todo remove obsolete parameter name checks
    /// @todo make the settingsChanged parameter work correctly by actually checking if parameters change or not
    bool settingsChanged = false;
    if(parameters.contains("BackendQueryInterval")) /// This is done for backwards compatibility, the new name for this parameter is ActionQueryInterval
    {
        m_actionQueryInterval = parameters.value("BackendQueryInterval").toInt() * 1000;
        if(m_actionQueryTimer->interval() != m_actionQueryInterval)
        {
            m_actionQueryTimer->setInterval(m_actionQueryInterval);
            m_actionQueryTimer->start();
            settingsChanged = true;
        }
    }
    else if(parameters.contains("ActionQueryInterval"))
    {
        m_actionQueryInterval = parameters.value("ActionQueryInterval").toInt() * 1000;
        if(m_actionQueryTimer->interval() != m_actionQueryInterval)
        {
            m_actionQueryTimer->setInterval(m_actionQueryInterval);
            m_actionQueryTimer->start();
            settingsChanged = true;
        }
    }

    if(parameters.contains("MaxPendingBackendQueries"))
    {
        m_backend->setMaxPendingBackendRequests(parameters.value("MaxPendingBackendQueries").toInt());
        settingsChanged = true;
    }

    if(parameters.contains("MaxRunningBackendQueries"))
    {
        m_backend->setMaxRunningRequests(parameters.value("MaxRunningBackendQueries").toInt());
        settingsChanged = true;
    }

    if(parameters.contains("BackendQueryTimeout"))
    {
        m_backend->setRestRequestTimeout(parameters.value("BackendQueryTimeout").toInt() * 1000);
        settingsChanged = true;
    }

    if(parameters.contains("SyncTrainLength"))
    {
        m_defaultSyncTrainLength = parameters.value("SyncTrainLength").toInt();
        settingsChanged = true;
    }

    if(parameters.contains("MinimumBackendQueryInterval"))
    {
        m_backend->setMinBackendQueryInterval(parameters.value("MinimumBackendQueryInterval").toInt());
        settingsChanged = true;
    }

    if(parameters.contains("VpnAddress"))
    {
        QString newAddress = parameters.value("VpnAddress").toString();
        if(!newAddress.isEmpty() && newAddress != m_vpnServerAddress)
        {
            if(updateVpnServerAddress(newAddress))
            {
                m_vpnServerAddress = newAddress;
                settingsChanged = true;
                /// @todo if the VPN is currently connected we probably should reconnect because the serveraddress changed
                emit vpnStatus(m_vpnServerAddress, m_vpnConnected, m_vpnIp);
            }
        }
    }

    return settingsChanged;
}

void ControllerCore::updateTagStatus(const QString &tagID, qint8 rssi, float voltage)
{
    QVariantMap status;
    status.insert("Voltage", voltage);
    status.insert("RSSI", rssi);
    status.insert("AccessPointId", m_apId);     ///< Is this OK?
    m_backend->putTagStatus(tagID, status);
}


QVariantMap ControllerCore::toMap() const
{
    QVariantMap map;
    QVariantList tempList;
    map.insert("APID", m_apId);
    tempList.clear();
    foreach(Action *a, m_apActions)
    {
        /// Because the Action JSON data that we receive from the backend is a bit weird we have to create this unnecessarily complicated list to preserve compatibility with the Action parsing in the newActions-method(s)
        QVariantMap temp;
        temp.insert("", a->toMap());
        tempList.append(temp);
    }
    map.insert("APActions", tempList);

    map.insert("ActionQueryInterval", m_actionQueryInterval/1000);
    map.insert("SyncTrainLength", m_defaultSyncTrainLength);
    if(!m_vpnServerAddress.isEmpty())
    {
        map.insert("VpnAddress", m_vpnServerAddress);
    }

    return map;
}

bool ControllerCore::updateVpnServerAddress(const QString &serverAddress) const
{
    /// Check if the given address is not empty
    if(serverAddress.isEmpty())
    {
#ifdef USE_UI
        emit rawOutput("ERROR: Given VPN server address was empty");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Given VPN server address was empty";
#endif
        return false;
    }

    QFile clientConf("/etc/openvpn/client.conf");
    if(!clientConf.open(QIODevice::ReadOnly | QIODevice::Text))
    {
#ifdef USE_UI
        emit rawOutput("ERROR: Could not open the openvpn client.conf file");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Could not open the openvpn client.conf file.";
#endif
        return false;
    }

    /// Read data and split it into a list
    QList<QByteArray> confData = clientConf.readAll().split('\n');
    /// Close file
    clientConf.close();

    /// Check if the reading/split worked
    if(confData.count() <= 1)
    {
#ifdef USE_UI
        emit rawOutput("ERROR: Error while reading client.conf");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Error while reading client.conf.";
#endif
        return false;
    }

    QRegExp rx("^remote ");
    for(int i = 0; i < confData.count(); i++)
    {
        if(rx.indexIn(confData.at(i)) == 0)
        {
            /// String found, remove from list
            confData.removeAt(i);
            /// Keep checking the file just in case, i.e. don't call break
        }
    }

    /// Insert new address to list
    QString temp = "remote " + serverAddress;
    confData.append(temp.toAscii());

    /// Open file again for writing
    if(!clientConf.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
    {
#ifdef USE_UI
        emit rawOutput("ERROR: Could not open the openvpn client.conf file");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Could not open the openvpn client.conf file.";
#endif
        return false;
    }

    /// Write data using a QTextStream
    QTextStream out(&clientConf);
    foreach(QByteArray line, confData)
    {
        out << line << "\n";
    }
    clientConf.close();
    return true;
}


void ControllerCore::shutDown()
{
#ifdef USE_UI
    emit rawOutput("Entered shutdown");
#else
    qDebug() << "Entered shutDown";
#endif
    /// Stop timers
    m_actionQueryTimer->stop();
    m_backupTimer->stop();
    /// Close MPipe
    m_client->closeSerialport();
    /// Save data
#ifdef USE_UI
    emit rawOutput("Saving data to disk");
#endif
    this->saveControllerData();
    /// Exit event loop
    /// @todo wait until pending backend requests are done
    emit exitEventLoop();
}


bool ControllerCore::checkForVpnConnection(const QString &interfaceName)
{
    QList<QNetworkInterface> interfaces = QNetworkInterface::allInterfaces();
    for(int i = 0; i < interfaces.count(); i++)
    {
        if(interfaces.at(i).name() == interfaceName)
        {
            /// Check the flags
            if(interfaces.at(i).flags().testFlag(QNetworkInterface::IsUp) && interfaces.at(i).flags().testFlag(QNetworkInterface::IsRunning))
            {
                /// Get the IPv4 address of the interface
                QList<QNetworkAddressEntry> entries = interfaces.at(i).addressEntries();
                foreach(QNetworkAddressEntry entry, entries)
                {
                    if(entry.ip().protocol() == QAbstractSocket::IPv4Protocol)
                    {
                        m_vpnIp = entry.ip().toString();
                        m_vpnConnected = true;
                        emit vpnStatus(m_vpnServerAddress, m_vpnConnected, m_vpnIp);
                        return true;
                    }
                }
            }
        }
    }
    m_vpnIp = "";
    m_vpnConnected = false;
    emit vpnStatus(m_vpnServerAddress, m_vpnConnected, m_vpnIp);
    return false;
}

void ControllerCore::resetAp()
{
    /// Delete all Actions
    m_pendingAction = NULL;
    while(!m_apActions.isEmpty())
    {
        delete m_apActions.takeFirst();
    }

    /// Save data to disk
    saveControllerData();
}
