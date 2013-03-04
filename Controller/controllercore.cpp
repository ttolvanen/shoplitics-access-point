#include "controllercore.h"

ControllerCore::ControllerCore(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                                                       DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend, QString apID, QObject *parent) :
    QObject(parent)
{
    m_comm              = comm;
    m_endpoint          = endpoint;
    m_client            = client;
    m_server            = server;
    m_display           = disp;
    m_backend           = backend;

    m_pendingAction     = NULL;
    m_defaultTagParams  = NULL;
    /// Try to read APID from radio ISFB 0x01
//    m_apID              = QString::number(m_server->UID(), 16).toUpper();
//    if(m_apID.length() < 16)
//    {
        m_apID          = apID;
//    }
    m_latestActionID    = Q_UINT64_C(0 - 1);

    m_maxBackendRequests = 20;

    m_restRequestTimeout = 20000;
    m_defaultSyncTrainLength = 112;

    /// Inform the backend that the software has started
    /// @todo Somehow get the reason of the (re)start
    logAPEvent(Client::NormalEvent, "AP Controller software has started", "");

    /// Query the backend for parameters
    RestRequest *request = new RestRequest(m_restRequestTimeout);
    m_backend->getAPParameters(m_apID, request);
    QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
    request->timer.start();
    m_backendRequests.append(request);

    m_backendQueryInterval = 5000;
    m_backendTimer         = new QTimer(this);
    QObject::connect(m_backendTimer, SIGNAL(timeout()), this, SLOT(queryBackend()));
    m_backendTimer->setInterval(m_backendQueryInterval);
    queryBackend();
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
    m_comm              = comm;
    m_endpoint          = endpoint;
    m_client            = client;
    m_server            = server;
    m_display           = disp;
    m_backend           = backend;

    if(data.contains("APID"))
    {
        m_apID = data.value("APID").toString();
    }
    else
    {
        /// Try to read APID from gateway ISFB 0x01
        bool ok;
        m_apID = QString::number(m_server->UID(ok), 16).toUpper();
        if(ok && m_apID.length() < 16)
        {
            /// @note This default value is used only because of testing purposes. It should be removed in the final version!
            m_apID = "00000000000000A1";
            /// The Controller cannot operate properly without a proper AP ID so we call qFatal here
    //        /// @todo maybe we should save the APID in a separate conf file as well, or keep the original conf file somewhere safe?
    //        qFatal("ERROR, no APID found in controllerconf-file and couldn't read the ID from the gateway memory");
        }
    }


    if(data.contains("LatestActionID"))
    {
        m_latestActionID = data.value("LatestActionID").toULongLong();
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: \"LatestActionID\" parameter not found in the parameter file, using default value";
        m_latestActionID = Q_UINT64_C(0 - 1);;
    }

    foreach(QVariant var, data.value("BackendRequests").toList())
    {
        RestRequest *request = new RestRequest(var.toMap());
        QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
        request->timer.start();
        m_backendRequests.append(request);
    }

/*    if(data.contains("MaxPendingRequests"))
    {
        m_maxBackendRequests = data.value("MaxPendingRequests").toInt();
    }
    else if(data.contains("MaxPendingQueries"))
    {
        m_maxBackendRequests = data.value("MaxPendingQueries").toInt();
    }
    else */if(data.contains("MaxPendingBackendQueries"))
    {
        m_maxBackendRequests = data.value("MaxPendingBackendQueries").toInt();
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: \"MaxPendingBackendQueries\" parameter not found in the parameter file, using default value";
        m_maxBackendRequests = 20;
    }


    if(data.contains("BackendQueryInterval"))
    {
        m_backendQueryInterval = data.value("BackendQueryInterval").toInt() * 1000;
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: \"BackendQueryInterval\" parameter not found in the parameter file, using default value";
        m_backendQueryInterval = 5000;
    }

    /*if(data.contains("QueryTimeout"))
    {
        m_restRequestTimeout = data.value("QueryTimeout").toInt() * 1000;
    }
    else */if(data.contains("BackendQueryTimeout"))
    {
        m_restRequestTimeout = data.value("BackendQueryTimeout").toInt() * 1000;
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: \"BackendQueryTimeout\" parameter not found in the parameter file, using default value";
        m_restRequestTimeout = 20000;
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

    m_pendingAction     = NULL;
    m_defaultTagParams  = NULL;

    /// Inform the backend that the software has started
    /// @todo Somehow get the reason of the (re)start
    logAPEvent(Client::NormalEvent, "AP Controller software has started", "");

    /// Query the backend for parameters
    RestRequest *request = new RestRequest(m_restRequestTimeout);
    m_backend->getAPParameters(m_apID, request);
    QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
    request->timer.start();
    m_backendRequests.append(request);

    m_backendTimer      = new QTimer(this);
    QObject::connect(m_backendTimer, SIGNAL(timeout()), this, SLOT(queryBackend()));
    m_backendTimer->setInterval(m_backendQueryInterval);
    queryBackend();
    m_backendTimer->start();

//    m_backupTimerInterval = 86400000; /// 24 hours
    m_backupTimerInterval = 3600000; /// 1 hour
    m_backupTimer         = new QTimer(this);
    QObject::connect(m_backupTimer, SIGNAL(timeout()), this, SLOT(saveControllerData()));
    m_backupTimer->setInterval(m_backupTimerInterval);
    m_backupTimer->start();
}

void ControllerCore::backendResponseHandler(int serverID, bool ok, quint32 requestID, QVariant responseData)
{
    Q_UNUSED(serverID);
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
            /// @obsolete Obsolete request
            case BackendRestConnection::GetAPActionIDList:
                /// Check if the request was successful
                if(ok)
                {
                    request->timer.stop();
                    m_backendRequests.removeAll(request);
                    delete request;
                }
            break;

            case BackendRestConnection::GetAction:
                /// @obsolete We might not need to query single actions(?)
                request->timer.stop();
                m_backendRequests.removeAll(request);
                delete request;
                /// Check if the request was successful
                if(ok)
                {
                    this->newActions(responseData);
                }
            break;

            case BackendRestConnection::GetActions:
                if(!ok)
                {
                    /// Check if we can just delete the request here and let the m_backendTimer do the "retrying"
                    if(m_restRequestTimeout > m_backendQueryInterval)
                    {
                        request->timer.stop();
                        m_backendRequests.removeAll(request);
                        delete request;
                    }
                }
                else
                {
                    request->timer.stop();
                    m_backendRequests.removeAll(request);
                    delete request;
                    this->newActions(responseData);
                }
            break;

            case BackendRestConnection::DeleteAPAction:
                if(ok)
                {
                    request->timer.stop();
                    m_backendRequests.removeAll(request);
                    this->actionDeletedFromBackend(request->parameters.at(1).toString());
                    delete request;
                }
            break;

            case BackendRestConnection::PutTag:
            case BackendRestConnection::PutNewTag:
                if(ok)
                {
                    request->timer.stop();
                    m_backendRequests.removeAll(request);
                    delete request;
                }
            break;

            case BackendRestConnection::GetAPParameters:
            if(ok)
            {
                /// @todo Don't stop the timer until you check that the response data is OK!
                request->timer.stop();
                m_backendRequests.removeAll(request);
                if(request->parameters.count() >= 2)
                {
                    /// Delete GetAPParametersAction from the backend
                    RestRequest *newreq = new RestRequest();
                    /// The Action's ID is stored in the request parameters
                    m_backend->deleteAction(m_apID, request->parameters.at(1).toString(), newreq);
                    QObject::connect(newreq, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                    newreq->timer.start();
                    m_backendRequests.append(newreq);
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
                }
                this->setParameters(responseData.toMap());
                delete request;
            }
            break;

            case BackendRestConnection::PostAPEvent:
            case BackendRestConnection::PostTagEvent:
            if(ok)
            {
                request->timer.stop();
                m_backendRequests.removeAll(request);
                delete request;
            }
            break;

            default:
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Unsupported or unknown request type found in m_backendRequests list";
                /// @todo Do we delete this request or not?
            break;
        }
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Received an unexpected response from the backend";
    }
}



void ControllerCore::messageHandler(const MPipeMessage &receivedMsg)
{
    if(receivedMsg.DirectiveID() == ALP::DirID_Logger)
    {
        /// Temporary fix to parse the actual log string from the message
        /// @todo Create separate Logger Message classes for different Logger messages
        if(receivedMsg.DirectiveCMD() == 2)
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
        else if(receivedMsg.DirectiveCMD() == ALP::DirCMD_LogApEvent)
        {
            MPipe_Logger_APEvent *apEventMsg = (MPipe_Logger_APEvent*)&receivedMsg;

            Client::EventType eventType = apEventMsg->eventType();
            quint32 eventCode = apEventMsg->eventCode();
            QString message = apEventMsg->message();

            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Received an Log AP Event message: " << message << " Details: " << (QString("0x") + QString::number(eventCode, 16));

            if(m_backendRequests.count() < m_maxBackendRequests)
            {
                /// Send logger message to backend
                RestRequest *request = new RestRequest();

                m_backend->postAPEvent(m_apID, eventType, message, "Event code: 0x" + QString::number(eventCode, 16), request);

                QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                request->timer.start();
                m_backendRequests.append(request);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Received a logger message: " << receivedMsg.payload();
        }        
    }
}

void ControllerCore::actionDeletedFromBackend(const QString &actionID)
{
    /// This apparently was not a Tag action, search AP Actions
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

void ControllerCore::actionDone(const QString &actionID)
{
//    if(m_backendRequests.count() < m_maxBackendRequests)
//    {
        RestRequest *request = new RestRequest();
        m_backend->deleteAction(m_apID, actionID, request);
        QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
        request->timer.start();
        m_backendRequests.append(request);
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
//    }
}

void ControllerCore::apActionDone(const QString &actionID, bool local)
{
    /// Reset m_pendingAction
    /// @todo What if the ActionID's don't match?! :O
    if(m_pendingAction != NULL && m_pendingAction->actionID() == actionID) m_pendingAction = NULL;

    /// Local Actions should be deleted immediately
    if(local)
    {
        this->removeDoneAPAction(actionID);
    }
    else
    {
        this->actionDone(actionID);
    }
}

void ControllerCore::apActionFailed(const QString &actionID, bool local, const QString &failMessage, const QString &actionDetails)
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "An AP Action has failed!";

    /// Reset m_pendingAction
    /// @todo What if the ActionID's don't match?! :O
    if(m_pendingAction != NULL && m_pendingAction->actionID() == actionID) m_pendingAction = NULL;

    if(local)
    {
        /// @note Can we just delete locally created AP Actions like this when they fail?
        this->apActionDone(actionID, local);
        this->logAPEvent(Client::ErrorEvent, "A locally created AP Action has failed:" + failMessage, actionDetails);
    }
    else
    {
        this->logAPEvent(Client::ErrorEvent, "An AP Action, ID " + actionID + "has failed:" + failMessage, actionDetails);
    }
}

void ControllerCore::logTagEvent(const QString &targetID, Client::EventType eventType, const QString &message, const QString &details)
{
    if(m_backendRequests.count() < m_maxBackendRequests)
    {
        RestRequest *request = new RestRequest();
        m_backend->postTagEvent(targetID, m_apID, eventType, message, details, request);

        QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
        request->timer.start();
        m_backendRequests.append(request);
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
    }
}

void ControllerCore::logAPEvent(Client::EventType eventType, const QString &message, const QString &details)
{
//    if(m_backendRequests.count() < m_maxBackendRequests)
//    {
        RestRequest *request = new RestRequest();
        m_backend->postAPEvent(m_apID, eventType, message, details, request);

        QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
        request->timer.start();
        m_backendRequests.append(request);
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
//    }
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
    bool getactions = false;
    bool gettags    = false;

    /// Check if there are already pending GetActions or GetAPTags request(s), if there is don't make a new one(s)
    foreach(RestRequest *request, m_backendRequests)
    {
        if(request->requestType == BackendRestConnection::GetActions) getactions = true;
        if(request->requestType == BackendRestConnection::GetAction) getactions = true;
        if(request->requestType == BackendRestConnection::GetAPTags) gettags = true;
        /// No need to go through the rest of the requests if both type of requests have already been found
        if(getactions && gettags) break;
    }

    if(!getactions)
    {
        RestRequest *request = new RestRequest();
        m_backend->getActions(m_apID, QString::number(m_latestActionID + Q_UINT64_C(1)), request);
        QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
        request->timer.start();
        m_backendRequests.append(request);

        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
//        if(m_backend->getActions(m_apID, QString::number((quint64)m_latestActionID + 1), request))
//        {
//            QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
//            request->timer.start();
//            m_backendRequests.append(request);

//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
//        }
//        else
//        {
//            delete request;
//        }
    }
}

bool ControllerCore::setParameters(const QVariantMap &parameters)
{
    /// @todo remove obsolete parameter name checks
    bool settingsChanged = false;
    if(parameters.contains("BackendQueryInterval"))
    {
        m_backendQueryInterval = parameters.value("BackendQueryInterval").toInt() * 1000;
        if(m_backendTimer->interval() != m_backendQueryInterval)
        {
            m_backendTimer->setInterval(m_backendQueryInterval);
            m_backendTimer->start();
            settingsChanged = true;
        }
    }

    if(parameters.contains("MaxPendingQueries"))
    {
        m_maxBackendRequests = parameters.value("MaxPendingQueries").toInt();
        settingsChanged = true;
    }
    else if(parameters.contains("MaxPendingBackendQueries"))
    {
        m_maxBackendRequests = parameters.value("MaxPendingBackendQueries").toInt();
        settingsChanged = true;
    }

    if(parameters.contains("MaxRunningQueries"))
    {
        m_backend->setMaxRunningRequests(parameters.value("MaxRunningQueries").toInt());
        settingsChanged = true;
    }
    else if(parameters.contains("MaxRunningBackendQueries"))
    {
        m_backend->setMaxRunningRequests(parameters.value("MaxRunningBackendQueries").toInt());
        settingsChanged = true;
    }

/*    if(parameters.contains("QueryTimeout"))
    {
        m_restRequestTimeout = parameters.value("QueryTimeout").toInt() * 1000;
        settingsChanged = true;
    }
    else */if(parameters.contains("BackendQueryTimeout"))
    {
        m_restRequestTimeout = parameters.value("BackendQueryTimeout").toInt() * 1000;
        settingsChanged = true;
    }

    if(parameters.contains("SyncTrainLength"))
    {
        m_defaultSyncTrainLength = parameters.value("SyncTrainLength").toInt();
        settingsChanged = true;
    }

    return settingsChanged;
}

/// @obsolete Do we use this method at all?
void ControllerCore::updateRSSI(const QString &tagID, qint8 rssi)
{
    if(m_backendRequests.count() < m_maxBackendRequests)
    {
    //    RESTRequest *request = new RESTRequest();
        m_backend->putTagRSSIValue(tagID, rssi/*, request*/);
    //    request->timer.start();
    //    m_backendRequests.append(request);
    }
}

void ControllerCore::updateTagStatus(const QString &tagID, qint8 rssi, float voltage)
{
    if(m_backendRequests.count() < m_maxBackendRequests)
    {
        RestRequest *request = new RestRequest();
        m_backend->putTag(tagID, rssi, voltage, request);
        QObject::connect(request, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
        request->timer.start();
        m_backendRequests.append(request);
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
    }
}

void ControllerCore::retryRequest(RestRequest *request)
{
    /// First we check if the REST request is pending
    if(request->pending)
    {
        /// remove requestID dynamic property by setting an invalid QVariant
        /// requestID property is removed to stop BackendRestConnection from emitting the response signal in the request finished handler
        /// (plus some other reason(s)? )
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

//    if(m_backendRequests.count() < m_maxBackendRequests)
//    {
        /// Check the request type and then redo it
        switch(request->requestType)
        {
            case BackendRestConnection::GetActions:
            queryBackend();
            break;

            case BackendRestConnection::DeleteAPAction:
            {
                RestRequest *newreq = new RestRequest(m_restRequestTimeout);
                m_backend->deleteAction(request->parameters.at(0).toString(), request->parameters.at(1).toString(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRestConnection::PutNewTag:
            {
                RestRequest *newreq = new RestRequest(m_restRequestTimeout);
                m_backend->putNewTag(request->parameters.at(0).toString(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRestConnection::PutTag:
            {
                RestRequest *newreq = new RestRequest(m_restRequestTimeout);
                m_backend->putTag(request->parameters.at(0).toString(), request->parameters.at(1).toInt(), request->parameters.at(2).toFloat(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

//            case BackendRESTConnection::PutSCTag:
//            {
//                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
//                m_backend->putSCTag(request->parameters.at(0).toString(), request->parameters.at(1).toInt(), request->parameters.at(2).toFloat(),
//                                    request->parameters.at(3).toString(), request->parameters.at(4).toUInt(), request->parameters.at(5).toUInt(),
//                                    request->parameters.at(6).toLongLong(), request->parameters.at(7).toList(), newreq);
//                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
//                newreq->timer.start();
//                m_backendRequests.append(newreq);
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
//            }
//            break;

            case BackendRestConnection::PutTagVoltage:
            {
                RestRequest *newreq = new RestRequest(m_restRequestTimeout);
                m_backend->putTagVoltage(request->parameters.at(0).toString(), request->parameters.at(1).toFloat(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRestConnection::PutTagRSSIValue:
            {
                RestRequest *newreq = new RestRequest(m_restRequestTimeout);
                m_backend->putTagRSSIValue(request->parameters.at(0).toString(), request->parameters.at(1).toInt(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRestConnection::GetAPTags:
            /// We can just delete this request, it will be automatically retried when m_backendTimer times out
            break;

//            case BackendRESTConnection::GetContent:
//            {
//                /// @note This request is always(?) made by/because of an Action, should we handle the retrying somehow differently?
//                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
//                m_backend->getContent(request->parameters.at(0).toString(), request->parameters.at(1).toUInt(), newreq);
//                /// If there is an Action ID in the request parameters add it to the new request parameters as well so we can delete the Action in the response Handler
//                if(request->parameters.count() >= 3)
//                {
//                    newreq->parameters.append(request->parameters.at(2).toString());
//                }
//                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
//                newreq->timer.start();
//                m_backendRequests.append(newreq);
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
//            }
//            break;

            case BackendRestConnection::GetAPParameters:
            {
                RestRequest *newreq = new RestRequest(m_restRequestTimeout);
                m_backend->getAPParameters(request->parameters.at(0).toString(), newreq);
                /// If there is an Action ID in the request parameters add it to the new request parameters as well so we can delete the Action in the response Handler
                if(request->parameters.count() >= 2)
                {
                    newreq->parameters.append(request->parameters.at(1).toString());
                }
                QObject::connect(newreq, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRestConnection::PostAPEvent:
            {
                RestRequest *newreq = new RestRequest(m_restRequestTimeout);
                m_backend->postAPEvent(request->parameters.at(0).toString(), (Client::EventType)request->parameters.at(1).toInt(),
                                       request->parameters.at(2).toString(), request->parameters.at(3).toString(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRestConnection::PostTagEvent:
            {
                RestRequest *newreq = new RestRequest(m_restRequestTimeout);
                m_backend->postTagEvent(request->parameters.at(0).toString(), request->parameters.at(1).toString(), (Client::EventType)request->parameters.at(2).toInt(),
                                        request->parameters.at(3).toString(), request->parameters.at(4).toString(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRestConnection::PostRSSIRecords:
            {
                RestRequest *newreq = new RestRequest(m_restRequestTimeout);
                m_backend->postRSSIRecords(request->parameters.at(0).toString(), request->parameters.at(1).toList(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RestRequest*)), this, SLOT(retryRequest(RestRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            default:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Unsupported or unknown request type found in m_backendRequests list";
            break;
        }
//    }

    /// Delete the old request object
    delete request;
}

QVariantMap ControllerCore::toMap() const
{
    QVariantMap map;
    QVariantList tempList;
    foreach(RestRequest *req, m_backendRequests)
    {
        /// Don't insert get Action requests
        if(req->requestType != BackendRestConnection::GetActions)
        {
            tempList.append(req->toMap());
        }
    }
    map.insert("BackendRequests", tempList);
    map.insert("LatestActionID", m_latestActionID);
    map.insert("APID", m_apID);
    tempList.clear();
    foreach(Action *a, m_apActions)
    {
        /// Because the Action JSON data that we receive from the backend is a bit weird we have to create this unnecessarily complicated list to preserve compatibility with the Action parsing in the newActions-method(s)
        QVariantMap temp;
        temp.insert("", a->toMap());
        tempList.append(temp);
    }
    map.insert("APActions", tempList);
    map.insert("MaxPendingBackendQueries", m_maxBackendRequests);
    map.insert("BackendQueryInterval", m_backendQueryInterval/1000);
    map.insert("BackendQueryTimeout", m_restRequestTimeout/1000);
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
