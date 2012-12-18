#include "controllercore.h"

ControllerCore::ControllerCore(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                                                       DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, /*quint64*/QString apID, QObject *parent) :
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
    m_latestActionID    = 0 - 1;

    m_maxBackendRequests = 20;

    m_restRequestTimeout = 20000;
    m_defaultSyncTrainLength = 112;

    /// Query the backend for parameters
//    /// @test Commmented for testing purposes
    RESTRequest *request = new RESTRequest(m_restRequestTimeout);
    m_backend->getAPParameters(m_apID, request);
    QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
    request->timer.start();
    m_backendRequests.append(request);

    m_backendQueryInterval = 5000;
    m_backendTimer      = new QTimer(this);
    QObject::connect(m_backendTimer, SIGNAL(timeout()), this, SLOT(queryBackend()));
    m_backendTimer->setInterval(m_backendQueryInterval);
    m_backendTimer->start();

    m_backupTimerInterval = 86400000; /// 24 hours
    m_backupTimer         = new QTimer(this);
    QObject::connect(m_backupTimer, SIGNAL(timeout()), this, SLOT(saveControllerData()));
    m_backupTimer->setInterval(m_backupTimerInterval);
//    m_backupTimer->start();
}



ControllerCore::ControllerCore(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend,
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
        m_apID = QString::number(m_server->UID(), 16).toUpper();
        if(m_apID.length() < 16)
        {
            /// @note This default value is used only because of testing purposes. It should be removed in the final version!
            m_apID = "00000000000000A1";
            /// The Controller cannot operate properly without an AP ID so we call qFatal here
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
        m_latestActionID = 0 - 1;
    }

    foreach(QVariant var, data.value("BackendRequests").toList())
    {
        RESTRequest *request = new RESTRequest(var.toMap());
        QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
        request->timer.start();
        m_backendRequests.append(request);
    }

    if(data.contains("MaxPendingRequests"))
    {
        m_maxBackendRequests = data.value("MaxPendingRequests").toInt();
    }
    else if(data.contains("MaxPendingQueries"))
    {
        m_maxBackendRequests = data.value("MaxPendingQueries").toInt();
    }
    else if(data.contains("MaxPendingBackendQueries"))
    {
        m_maxBackendRequests = data.value("MaxPendingBackendQueries").toInt();
    }
    else
    {
        m_maxBackendRequests = 20;
    }

//    if(data.contains("MaxRunningQueries"))
//    {
//        m_backend->setMaxRunningRequests(parameters.value("MaxRunningQueries").toInt());
//    }
//    else if(data.contains("MaxRunningBackendQueries"))
//    {
//        m_backend->setMaxRunningRequests(parameters.value("MaxRunningBackendQueries").toInt());
//    }

    if(data.contains("BackendQueryInterval"))
    {
        m_backendQueryInterval = data.value("BackendQueryInterval").toInt() * 1000;
    }
    else
    {
        m_backendQueryInterval = 5000;
    }

    if(data.contains("QueryTimeout"))
    {
        m_restRequestTimeout = data.value("QueryTimeout").toInt() * 1000;
    }
    else if(data.contains("BackendQueryTimeout"))
    {
        m_restRequestTimeout = data.value("BackendQueryTimeout").toInt() * 1000;
    }
    else
    {
        m_restRequestTimeout = 20000;
    }

    if(data.contains("SyncTrainLength"))
    {
        m_defaultSyncTrainLength = data.value("SyncTrainLength").toInt();
    }
    else
    {
        m_defaultSyncTrainLength = 112;
    }

    m_pendingAction     = NULL;
    m_defaultTagParams  = NULL;

    /// Query the backend for parameters
    /// @test Commmented for testing purposes
    RESTRequest *request = new RESTRequest(m_restRequestTimeout);
    m_backend->getAPParameters(m_apID, request);
    QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
    request->timer.start();
    m_backendRequests.append(request);

    m_backendTimer      = new QTimer(this);
    QObject::connect(m_backendTimer, SIGNAL(timeout()), this, SLOT(queryBackend()));
    m_backendTimer->setInterval(m_backendQueryInterval);
    m_backendTimer->start();

    m_backupTimerInterval = 86400000; /// 24 hours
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
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: ";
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

//        /// Don't stop the timer unless the request has been successful. In failure situations the request will be retried when the timer times out
//        /// Stop request timer
//        /// @todo connect request->reply::finished() signal to the timer's stop() slot
//        request->timer.stop();

        /// Check the request type and handle the response accordingly
        /// @note Failed requests are not handled here, they are handled in the request timeout handler.
        ///       Therefore we only stop the request timer if the request is successful (or if we don't want to retry it).
        switch(request->requestType)
        {
            /// @obsolete Obsolete request
            case BackendRESTConnection::GetAPActionIDList:
                /// Check if the request was successful
                if(ok)
                {
                    request->timer.stop();
                    m_backendRequests.removeAll(request);
                    delete request;
                /// Parse json
                /// @note Should this parsing be done in the newActionIDs method?
//                    QMap<QString, QString> actionIDList;

//                    QVariantList actions = responseData.toMap().value("Actions").toList();

//                    foreach(QVariant action, actions)
//                    {
//                        actionIDList.insertMulti(action.toMap().value("TargetDeviceID").toString(), action.toMap().value("ActionID").toString());
//                    }
//                    this->newActionIDs(actionIDList);
                }
            break;

            case BackendRESTConnection::GetAction:
//                    this->newAction(responseData);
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

            case BackendRESTConnection::GetActions:
                request->timer.stop();
                m_backendRequests.removeAll(request);
                delete request;
                if(ok)
                {
                    this->newActions(responseData);
                }
            break;

            case BackendRESTConnection::DeleteAPAction:
                if(ok)
                {
                    request->timer.stop();
                    m_backendRequests.removeAll(request);
                    this->actionDeletedFromBackend(request->parameters.at(1).toString());
                    delete request;
                }
            break;

            case BackendRESTConnection::PutTag:
//            case BackendRESTConnection::PutSCTag:
            case BackendRESTConnection::PutNewTag:
                if(ok)
                {
                    request->timer.stop();
                    m_backendRequests.removeAll(request);
                    delete request;
                }
            break;

                /// @todo This should be in ES_Core::backendResponseHandler(?)
            case BackendRESTConnection::GetAPTags:
                request->timer.stop();
                m_backendRequests.removeAll(request);
                delete request;
                if(ok)
                {
                    this->newTags(responseData);
                }
            break;

//            case BackendRESTConnection::GetContent:
//            if(ok)
//            {
//                /// @todo Don't stop the timer until you check that the response data is OK!
//                request->timer.stop();
//                m_backendRequests.removeAll(request);
////                if(m_backendRequests.count() < m_maxBackendRequests)
////                {
//                if(request->parameters.count() >= 3)
//                {
//                    /// Delete GetContentAction from the backend
//                    RESTRequest *newreq = new RESTRequest();
//                    /// The Action's ID is stored in the request parameters
//                    m_backend->deleteAction(m_apID, request->parameters.at(2).toString(), newreq);
//                    QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
//                    newreq->timer.start();
//                    m_backendRequests.append(newreq);
//                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
//                }
////                }
//                this->newContent(responseData);
//                delete request;
//            }
//            break;

            case BackendRESTConnection::GetAPParameters:
            if(ok)
            {
                /// @todo Don't stop the timer until you check that the response data is OK!
                request->timer.stop();
                m_backendRequests.removeAll(request);
//                if(m_backendRequests.count() < m_maxBackendRequests)
//                {
                if(request->parameters.count() >= 2)
                {
                    /// Delete GetAPParametersAction from the backend
                    RESTRequest *newreq = new RESTRequest();
                    /// The Action's ID is stored in the request parameters
                    m_backend->deleteAction(m_apID, request->parameters.at(1).toString(), newreq);
                    QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                    newreq->timer.start();
                    m_backendRequests.append(newreq);
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
                }
//                }
                this->setParameters(responseData.toMap());
                delete request;
            }
            break;

//            case BackendRESTConnection::PostRTLS:
            case BackendRESTConnection::PostAPEvent:
            case BackendRESTConnection::PostTagEvent:
//            case BackendRESTConnection::PostRSSIRecords:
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

//        request->deleteLater();
//        delete request;
//        /// If the the request was ok, delete it
//        if(ok)
//        {
//            if(request != NULL) delete request;
//        }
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
        /// @todo Check logger message type
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Received a logger message: " << receivedMsg.payload();
        if(m_backendRequests.count() < m_maxBackendRequests)
        {
            /// Send logger message to backend
            RESTRequest *request = new RESTRequest();

            /// @todo We must create out own logger message type/structure so we can get the tagID from the message. Also we need to send the event type in the logger message
    //        m_backend->postTagEvent()
            m_backend->postAPEvent(m_apID, Client::NormalEvent, receivedMsg.payload(), "", request);

            QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
            request->timer.start();
            m_backendRequests.append(request);
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
        }
    }
}

void ControllerCore::actionDeletedFromBackend(const QString &actionID)
{
    /// @todo Having the target ID here would help a lot!
    /// First search all tags for the action
    foreach (Tag *tag, m_tags)
    {
        /// Returns true if this action was in the tag's action queue and it was successfully deleted
        if(tag->removeDoneAction(actionID))
        {
            /// Action IDs are unique(?), no need to continue searching
            return;
        }
    }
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
        RESTRequest *request = new RESTRequest();
        m_backend->deleteAction(m_apID, actionID, request);
        QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
        request->timer.start();
        m_backendRequests.append(request);
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
//    }
}

void ControllerCore::apActionDone(const QString &actionID, bool local)
{


    /// Reset m_pendingAction
    /// @todo What if the ActionID's don't match?! :O
    if(m_pendingAction->actionID() == actionID) m_pendingAction = NULL;

//    /// Check if this was an AP Firmware Action in which case we need to save data and reboot
//    foreach(Action *a, m_apActions)
//    {
//        if(a->actionID() == actionID)
//        {
//            if(a->type() == Action::APFirmwareActionType)
//            {
//                if(((APFirmwareAction*)a)->firmwareType() = "AccessPoint")
//                {
//                    /// Stop timers
//                    this->m_backendTimer->stop();
//                    this->m_backupTimer->stop();
//                    /// Delete local action immediately
//                    /// @note This should never happen, AP Firmware Actions are never local(?)
//                    if(local)
//                    {
//                        this->removeDoneAPAction(actionID);
//                    }
//                    else
//                    {
//                        /// Create a RESTRequest for deleting this action but don't run it, it will be ran after restart
//                        RESTRequest req = new RESTRequest();
//                        m_backend->deleteAction()
//                    }
//                    this->saveControllerData();
//                }
//            }
//            else
//            {
//                /// Not an AP Firmware Action, break out from foreach-loop
//                break;
//            }
//        }
//    }

    /// Local Actions should be deleted immediately
    if(local)
    {
        this->removeDoneAPAction(actionID);
    }
    else
    {
        this->actionDone(actionID);
//        /// Send a delete request to the backend
//        BackendRESTConnection::RESTRequest *request;
//        if(m_backend->deleteAction(m_apID, actionID, request))
//        {
//            m_backendRequests.append(request);
//        }
//        else
//        {
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Failed to send delete Action request";
//        }
    }
    //    this->actionHandler();
}

void ControllerCore::apActionFailed(const QString &actionID, bool local, const QString &failMessage, const QString &actionDetails)
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "An AP Action has failed!";
    /// @todo Check if the failed action was m_pendingAction (should be!)
//    m_pendingAction = NULL;

    if(local)
    {
        /// @note Can we just delete locally created AP Actions like this when they fail?
        this->apActionDone(actionID, local);
        this->logAPEvent(Client::ErrorEvent, "A locally created AP Action has failed:" + failMessage, actionDetails);
    }
    else
    {
        this->logAPEvent(Client::ErrorEvent, "An AP Action ID" + actionID + "has failed:" + failMessage, actionDetails);
    }
}

void ControllerCore::logTagEvent(const QString &targetID, Client::EventType eventType, const QString &message, const QString &details)
{
    if(m_backendRequests.count() < m_maxBackendRequests)
    {
        RESTRequest *request = new RESTRequest();
        m_backend->postTagEvent(targetID, m_apID, eventType, message, details, request);

        QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
        request->timer.start();
        m_backendRequests.append(request);
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
    }
}

void ControllerCore::logAPEvent(Client::EventType eventType, const QString &message, const QString &details)
{
    if(m_backendRequests.count() < m_maxBackendRequests)
    {
        RESTRequest *request = new RESTRequest();
        m_backend->postAPEvent(m_apID, eventType, message, details, request);

        QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
        request->timer.start();
        m_backendRequests.append(request);
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
    }
}

void ControllerCore::actionHandler()
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Entered actionHandler";
    /// Check if there is already a running Action
    if(m_pendingAction == NULL)
    {
        foreach (Action *a, m_apActions)
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Found an Action in the action queue";
            /// Get the next undone action
            if(!a->isDone())
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Found Action was undone! Running it.";
                m_pendingAction = a;
//                /// Run the action
//                /// GetContentActions don't have their own handlers, we have to run the "manually"
//                if(a->type() == Action::ContentActionType && ((ContentAction*)(a))->contentActionType() == ContentAction::GetContentActionType)
//                {
//                    RESTRequest *request = new RESTRequest();
//                    m_backend->getContent(m_apID, m_latestContentSerialNum, request);
//                    QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
//                    request->timer.start();
//                    m_backendRequests.append(request);
//                    return;
//                }
//                else
//                {
                    a->run();
                    return;
//                }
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
    foreach(RESTRequest *request, m_backendRequests)
    {
        if(request->requestType == BackendRESTConnection::GetActions) getactions = true;
        if(request->requestType == BackendRESTConnection::GetAction) getactions = true;
        if(request->requestType == BackendRESTConnection::GetAPTags) gettags = true;
        /// No need to go through the rest of the requests if both type of requests have already been found
        if(getactions && gettags) break;
    }

    if(!getactions)
    {
        RESTRequest *request = new RESTRequest();
        if(m_backend->getActions(m_apID, QString::number((quint64)m_latestActionID + 1/*, 16*/), request))
        /// Testing
//        if(m_backend->getAction(m_apID, "1", request))      /// .../AP/APID/ActionQueue/1
    //    if(m_backend->getActions(m_apID, "0", request))     /// .../AP/APID/ActionQueue?min=0
//        if(m_backend->getActions(m_apID, request))          /// .../AP/APID/ActionQueue
        {
            QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
            request->timer.start();
            m_backendRequests.append(request);

            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
        }
        else
        {
            delete request;
        }
    }

    /// @todo Perhaps use a separate timer & callback for querying tags since we might not want to query them as often (or as rarely) as the actions!
//    if(!gettags)
//    {
//        RESTRequest *request = new RESTRequest();
//        if(m_backend->getAPTags(m_apID, request))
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
    //    }
}

void ControllerCore::setParameters(const QVariantMap &parameters)
{
    if(parameters.contains("BackendQueryInterval"))
    {
        m_backendQueryInterval = parameters.value("BackendQueryInterval").toInt() * 1000;
        m_backendTimer->setInterval(m_backendQueryInterval);
    }

    if(parameters.contains("MaxPendingQueries"))
    {
        m_maxBackendRequests = parameters.value("MaxPendingQueries").toInt();
    }
    else if(parameters.contains("MaxPendingBackendQueries"))
    {
        m_maxBackendRequests = parameters.value("MaxPendingBackendQueries").toInt();
    }

    if(parameters.contains("MaxRunningQueries"))
    {
        m_backend->setMaxRunningRequests(parameters.value("MaxRunningQueries").toInt());
    }
    else if(parameters.contains("MaxRunningBackendQueries"))
    {
        m_backend->setMaxRunningRequests(parameters.value("MaxRunningBackendQueries").toInt());
    }

    if(parameters.contains("QueryTimeout"))
    {
        m_restRequestTimeout = parameters.value("QueryTimeout").toInt() * 1000;
    }
    else if(parameters.contains("BackendQueryTimeout"))
    {
        m_restRequestTimeout = parameters.value("BackendQueryTimeout").toInt() * 1000;
    }

    if(parameters.contains("SyncTrainLength"))
    {
        m_defaultSyncTrainLength = parameters.value("SyncTrainLength").toInt();
    }
}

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
        RESTRequest *request = new RESTRequest();
    //    if(m_backend->putTag(tagID, rssi, voltage, request))
    //    {
    //        m_backendRequests.append(request);
    //    }
    //    else
    //    {
    //        /// @todo Retry request later?
    //        delete request;
    //    }
        m_backend->putTag(tagID, rssi, voltage, request);
        QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
        request->timer.start();
        m_backendRequests.append(request);
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
    }
}

void ControllerCore::retryRequest(RESTRequest *request)
{
    /// First we check if there is an ongoing REST request
//    if(request->reply != NULL)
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
            /// @note Will the software crash when reply::deleteLater is called in the request finished handler because request is deleted here?
//            request->reply->deleteLater();
//            request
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
        /// Check the request type and then redo it
        switch(request->requestType)
        {
    //        case BackendRESTConnection::PutAP:
    //        case BackendRESTConnection::PutAPSettings:
    //        case BackendRESTConnection::GetAPSettings:

    //        case BackendRESTConnection::GetAPActionIDList:
    //        case BackendRESTConnection::GetAction:
            case BackendRESTConnection::GetActions:
            /// We can just delete this request, it will be automatically retried when m_backendTimer times out
            break;
    //        case BackendRESTConnection::DeleteAPActionQueue:
            case BackendRESTConnection::DeleteAPAction:
            {
                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
                m_backend->deleteAction(request->parameters.at(0).toString(), request->parameters.at(1).toString(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

    //        case BackendRESTConnection::GetDefaultTagParameters:
    //        case BackendRESTConnection::PostAPAlert:
    //        case BackendRESTConnection::GetAPMeta:

            case BackendRESTConnection::PutNewTag:
            {
                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
                m_backend->putNewTag(request->parameters.at(0).toString(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRESTConnection::PutTag:
            {
                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
                m_backend->putTag(request->parameters.at(0).toString(), request->parameters.at(1).toInt(), request->parameters.at(2).toFloat(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRESTConnection::PutSCTag:
            {
                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
                m_backend->putSCTag(request->parameters.at(0).toString(), request->parameters.at(1).toInt(), request->parameters.at(2).toFloat(),
                                    request->parameters.at(3).toString(), request->parameters.at(4).toUInt(), request->parameters.at(5).toUInt(),
                                    request->parameters.at(6).toLongLong(), request->parameters.at(7).toList(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRESTConnection::PutTagVoltage:
            {
                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
                m_backend->putTagVoltage(request->parameters.at(0).toString(), request->parameters.at(1).toFloat(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRESTConnection::PutTagRSSIValue:
            {
                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
                m_backend->putTagRSSIValue(request->parameters.at(0).toString(), request->parameters.at(1).toInt(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRESTConnection::GetAPTags:
            /// We can just delete this request, it will be automatically retried when m_backendTimer times out
            break;

    //        case BackendRESTConnection::GetTagLocation:
    //        case BackendRESTConnection::GetRules:
            case BackendRESTConnection::GetContent:
            {
                /// @note This request is always(?) made by/because of an Action, should we handle the retrying somehow differently?
                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
                m_backend->getContent(request->parameters.at(0).toString(), request->parameters.at(1).toUInt(), newreq);
                /// If there is an Action ID in the request parameters add it to the new request parameters as well so we can delete the Action in the response Handler
                if(request->parameters.count() >= 3)
                {
                    newreq->parameters.append(request->parameters.at(2).toString());
                }
                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRESTConnection::GetAPParameters:
            {
                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
                m_backend->getAPParameters(request->parameters.at(0).toString(), newreq);
                /// If there is an Action ID in the request parameters add it to the new request parameters as well so we can delete the Action in the response Handler
                if(request->parameters.count() >= 2)
                {
                    newreq->parameters.append(request->parameters.at(1).toString());
                }
                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRESTConnection::PostAPEvent:
            {
                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
                m_backend->postAPEvent(request->parameters.at(0).toString(), (Client::EventType)request->parameters.at(1).toInt(),
                                       request->parameters.at(2).toString(), request->parameters.at(3).toString(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRESTConnection::PostTagEvent:
            {
                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
                m_backend->postTagEvent(request->parameters.at(0).toString(), request->parameters.at(1).toString(), (Client::EventType)request->parameters.at(2).toInt(),
                                        request->parameters.at(3).toString(), request->parameters.at(4).toString(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRESTConnection::PostRSSIRecords:
            {
                RESTRequest *newreq = new RESTRequest(m_restRequestTimeout);
                m_backend->postRSSIRecords(request->parameters.at(0).toString(), request->parameters.at(1).toList(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            default:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Unsupported or unknown request type found in m_backendRequests list";
            break;
        }
    }

    /// Delete the old request object
//    request->reply->deleteLater();
//    request->deleteLater();
    delete request;
}

QVariantMap ControllerCore::toMap() const
{
    QVariantMap map;
    QVariantList tempList;
    foreach(RESTRequest *req, m_backendRequests)
    {
        tempList.append(req->toMap());
    }
    map.insert("BackendRequests", tempList);
    map.insert("LatestActionID", m_latestActionID);
    map.insert("APID", m_apID);
    tempList.clear();
    foreach(Action *a, m_apActions)
    {
        /// Because the Action JSON data that we receive from the backend is a bit weird we have to create this unnecessarily complicated list to preserve compatibility with the Action parsing in the newActions-method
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
