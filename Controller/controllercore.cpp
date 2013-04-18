#include "controllercore.h"

ControllerCore::ControllerCore(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                               DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend, QString apId, QObject *parent) :
    QObject(parent)
{
    m_comm              = comm;
    m_endpoint          = endpoint;
    m_client            = client;
    m_server            = server;
    m_display           = disp;
    m_backend           = backend;
    m_backend->setbackendQueryIntervalPointer(&m_backendQueryInterval);

//    m_pendingAction     = NULL;
    m_defaultTagParams  = NULL;
    /// Try to read APID from radio ISFB 0x01
//    m_apID              = QString::number(m_server->UID(), 16).toUpper();
//    if(m_apID.length() < 16)
//    {
        m_apId          = apId;
//    }
    m_backend->setApId(m_apId);
//    m_latestActionID    = Q_UINT64_C(0 - 1);

    m_defaultSyncTrainLength = 112;

    /// Inform the backend that the software has started
    /// @todo Somehow get the reason of the (re)start
    m_backend->postApEvent(Client::NormalEvent, "AP Controller software has started", "");

    /// Query the backend for AP parameters
    m_backend->getAp();

    m_backendQueryInterval = 5000;
    m_backendTimer         = new QTimer(this);
    QObject::connect(m_backendTimer, SIGNAL(timeout()), this, SLOT(queryBackend()));
    m_backendTimer->setInterval(m_backendQueryInterval);
//    queryBackend();
    m_backendTimer->start();

//    m_backupTimerInterval = 86400000; /// 24 hours
    m_backupTimerInterval = 3600000; /// 1 hour
    m_backupTimer         = new QTimer(this);
    QObject::connect(m_backupTimer, SIGNAL(timeout()), this, SLOT(saveControllerData()));
    m_backupTimer->setInterval(m_backupTimerInterval);
    m_backupTimer->start();
}



ControllerCore::ControllerCore(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend,
                               const QVariantMap data, QObject *parent) :
    QObject(parent)
{
    m_comm      = comm;
    m_endpoint  = endpoint;
    m_client    = client;
    m_server    = server;
    m_display   = disp;
    m_backend   = backend;
    m_backend->setbackendQueryIntervalPointer(&m_backendQueryInterval);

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

//    if(data.contains("LatestActionID"))
//    {
//        m_latestActionID = data.value("LatestActionID").toULongLong();
//    }
//    else
//    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: \"LatestActionID\" parameter not found in the parameter file, using default value";
//        m_latestActionID = Q_UINT64_C(0 - 1);
//    }

    if(data.contains("BackendQueryInterval"))
    {
        m_backendQueryInterval = data.value("BackendQueryInterval").toInt() * 1000;
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: \"BackendQueryInterval\" parameter not found in the parameter file, using default value";
        m_backendQueryInterval = 5000;
    }


    if(data.contains("SyncTrainLength"))
    {
        m_defaultSyncTrainLength = data.value("SyncTrainLength").toInt();
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: \"SyncTrainLength\" parameter not found in the parameter file, using default value";
        m_defaultSyncTrainLength = 112;
    }

//    m_pendingAction     = NULL;
    m_defaultTagParams  = NULL;

    /// Inform the backend that the software has started
    /// @todo Somehow get the reason of the (re)start
    m_backend->postApEvent(Client::NormalEvent, "AP Controller software has started", "");

    /// Query the backend for AP parameters
    m_backend->getAp();

    m_backendTimer      = new QTimer(this);
    QObject::connect(m_backendTimer, SIGNAL(timeout()), this, SLOT(queryBackend()));
    m_backendTimer->setInterval(m_backendQueryInterval);
//    queryBackend();
    m_backendTimer->start();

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
        break;

    case BackendRestConnection::DeleteAPAction:
        this->actionDeletedFromBackend(responseData.toString());
        break;

    case BackendRestConnection::GetAp:
        this->setParameters(responseData.toMap().value("Parameters").toMap());
        break;

    case BackendRestConnection::PostApEvent:
    case BackendRestConnection::PostTagEvent:
        /// Do nothing
        break;

    default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Received a response to an unknown/unsupported RestRequest:" << static_cast<int>(requestType);
        /// @todo Do we delete this request or not?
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
//            /// Parse the actual data out of the payload
//            QString message = receivedMsg.payload().right(receivedMsg.payload().length() - 2);

            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Received a logger message: " << QString(receivedMsg.payload());

//            /// Parse the errorCode from the message
//            quint16 errorCode;
//            /// PURKKAA!
//            if(message == "PRE")
//            {
//                /// Parse error code
//                errorCode = qFromBigEndian<quint16>((uchar*)receivedMsg.payload().data());
//            }
//            else
//            {
//                errorCode = receivedMsg.payload().data()[0];
//            }

//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error code: 0x" << QString::number(errorCode, 16);

//            /// Check if we need to send this to the backend
//            if(!(receivedMsg.payload().data()[0] & 0x80))
//            {
//    //                /// @todo We must create out own logger message type/structure so we can get the tagID from the message. Also we need to send the event type in the logger message
//        //        m_backend->postTagEvent()

//                if(m_backendRequests.count() < m_maxBackendRequests)
//                {
//                    /// Send logger message to backend
//                    RESTRequest *request = new RESTRequest();

//                    m_backend->postAPEvent(m_apID, Client::NormalEvent, message, "Error code: 0x" + QString::number(errorCode, 16), request);

//    //                else
//    //                {
//    //                    m_backend->postAPEvent(m_apID, Client::NormalEvent, message, "", request);
//    //                }


//                    QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
//                    request->timer.start();
//                    m_backendRequests.append(request);
//                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
//                }
//            }
        }
        else if(receivedMsg.directiveCmd() == ALP::DirCMD_LogApEvent)
        {
            MPipe_Logger_APEvent *apEventMsg = (MPipe_Logger_APEvent*)&receivedMsg;

            Client::EventType eventType = apEventMsg->eventType();
            quint32 eventCode = apEventMsg->eventCode();
            QString message = apEventMsg->message();

            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Received an Log AP Event message: " << message << " Details: " << (QString("0x") + QString::number(eventCode, 16));

            m_backend->postApEvent(eventType, message, "Event code: 0x" + QString::number(eventCode, 16));
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Received a logger message: " << receivedMsg.payload();
        }        
    }
}

void ControllerCore::actionDeletedFromBackend(const QString &actionID)
{
    /// This apparently was not a Tag action, check "dummy" Actions
    if(m_dummyActions.keys().contains(actionID))
    {
        m_dummyActions.remove(actionID);
        return;
    }
    /// Not a Dummy Action, search AP Actions
    this->removeDoneAPAction(actionID);
}

void ControllerCore::updateDefaultTagParameters(QHash<QString, QHash<int, QByteArray> > *defaultTagParams)
{
    if(m_defaultTagParams != NULL)
    {
        delete m_defaultTagParams;
        m_defaultTagParams = defaultTagParams;
    }
}

void ControllerCore::apActionDone(const QString &actionID, bool local)
{
    /// Reset m_pendingAction
    /// @todo What if the ActionID's don't match?! :O
    if(m_pendingAction && m_pendingAction->actionID() == actionID) m_pendingAction = NULL;

    /// Local Actions should be deleted immediately
    if(local)
    {
        this->removeDoneAPAction(actionID);
    }
    else
    {
        m_backend->deleteAction(actionID);
    }
    /// Run next Action
    this->actionHandler();
}

void ControllerCore::apActionFailed(const QString &actionID, bool local, const QString &failMessage, const QString &actionDetails)
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "An AP Action has failed!";

    /// Reset m_pendingAction
    /// @todo What if the ActionID's don't match?! :O
    if(m_pendingAction && m_pendingAction->actionID() == actionID) m_pendingAction = NULL;

    if(local)
    {
        /// @note Can we just delete locally created AP Actions like this when they fail?
        this->apActionDone(actionID, local);
        m_backend->postApEvent(Client::ErrorEvent, "A locally created AP Action has failed:" + failMessage, actionDetails);
    }
    else
    {
        m_backend->postApEvent(Client::ErrorEvent, "An AP Action, ID " + actionID + "has failed:" + failMessage, actionDetails);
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
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "There already was a pending action, exiting actionHandler";
    }
}

bool ControllerCore::removeDoneAPAction(const QString &actionID)
{
    if(m_apActions.isEmpty()) return true; /// or false?
    else
    {
        /// Find the right Action object in the queue
        for(int i = 0; i < m_apActions.count(); i++)
        {
            if(m_apActions.at(i)->actionID() == actionID)
            {
                /// Action found, check if it is actually done (should always be?), then remove & delete it
                if(m_apActions.at(i)->isDone())
                {
                    delete m_apActions.takeAt(i);
                    return true;
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tried to delete an Action that was not done!";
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
    /// Check there are undone (AP) Actions. If so don't get new ones.
//    foreach(Action *a, m_apActions)
    if(!m_apActions.isEmpty())
    {
//        if(!a->isDone())
//        {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: AP Action(s) found. Not querying for more Actions.";
            /// Call actionHandler
            this->actionHandler();
            return;
//        }
    }

    if(!m_dummyActions.isEmpty())
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Action(s) found. Not querying for more Actions.";
        return;
    }

//    m_backend->getActions(QString::number(m_latestActionID + Q_UINT64_C(1)));
    m_backend->getAllActions();
}

bool ControllerCore::setParameters(const QVariantMap &parameters)
{
    /// @todo remove obsolete parameter name checks
    bool settingsChanged = false;
    if(parameters.contains("BackendQueryInterval")) /// @todo change the name of this parameter to ActionqueueQueryInterval (or something)
    {
        m_backendQueryInterval = parameters.value("BackendQueryInterval").toInt() * 1000;
        if(m_backendTimer->interval() != m_backendQueryInterval)
        {
            m_backendTimer->setInterval(m_backendQueryInterval);
            m_backendTimer->start();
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

    if(parameters.contains("RestRequestInterval"))
    {
        m_backend->setRestRequestInterval(parameters.value("RestRequestInterval").toInt() * 1000);
        settingsChanged = true;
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
//    map.insert("LatestActionID", m_latestActionID);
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

//    tempList.clear();
//    foreach(QString id, m_dummyActions.keys())
//    {
//        QVariantMap temp;
//        temp.insert(id, m_dummyActions.value(id).first);
//        tempList.append(temp);
//    }
//    map.insert("DummyActions", tempList);

    map.insert("BackendQueryInterval", m_backendQueryInterval/1000);
    map.insert("SyncTrainLength", m_defaultSyncTrainLength);

    return map;
}

void ControllerCore::shutDown()
{
    qDebug() << "Entered shutDown";
    /// Stop timers
    m_backendTimer->stop();
    m_backupTimer->stop();
    /// Close MPipe
    m_client->closeSerialport();
    /// Save data
    qDebug() << "Saving Controller data";
    this->saveControllerData();
    /// Exit event loop
    /// @todo wait until pending backend requests are done
    emit exitEventLoop();
}
