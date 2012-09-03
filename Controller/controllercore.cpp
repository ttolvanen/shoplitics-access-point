#include "controllercore.h"

ControllerCore::ControllerCore(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                                                       DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, quint64 apID, QObject *parent) :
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
    m_apID              = apID;
    m_latestActionID    = (quint64)18446744073709551615ull;//0 - 1;

    m_backendTimer      = new QTimer(this);
    QObject::connect(m_backendTimer, SIGNAL(timeout()), this, SLOT(queryBackend()));
    m_backendTimer->setInterval(BACKEND_QUERY_TIMEOUT);
    m_backendTimer->start();
}

void ControllerCore::backendResponseHandler(bool ok, quint32 requestID, QVariant responseData)
{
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
                request = m_backendRequests.takeAt(i);
                break;
            }
        }
        if(request == NULL)
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Could not find a RESTRequest object for a REST response";
            return;
        }

        /// Don't stop the timer unless the request has been successful. In failure situations the request will be retried when the timer times out
//        /// Stop request timer
//        /// @todo connect request->reply::finished() signal to the timer's stop() slot
//        request->timer.stop();

        /// Check the request type and handle the response accordingly
        switch(request->requestType)
        {
            /// @obsolete Obsolete request
            case BackendRESTConnection::GetAPActionIDList:
            {
                /// Check if the request was successful
                if(ok)
                {
                    request->timer.stop();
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
                else
                {
                    /// Request failed
                    request->timer.stop();
                    delete request;
                }
            }
            break;

            case BackendRESTConnection::GetAction:
//                    this->newAction(responseData);
                /// @obsolete We might not need to query single actions(?)
                /// Check if the request was successful
                if(ok)
                {
                    request->timer.stop();
                    this->newActions(responseData);
                    delete request;
                }
                else
                {
                    /// Request failed
                    request->timer.stop();
                    delete request;
                }
                break;

            case BackendRESTConnection::GetActions:
                if(ok)
                {
                    request->timer.stop();
                    this->newActions(responseData);
                    delete request;
                }
                else
                {
                    /// Request failed
                    /// We don't need to retry the request, it will be automatically retried when m_backendTimer times out
                    request->timer.stop();
                    delete request;
                }
            break;

            case BackendRESTConnection::DeleteAPAction:
                if(ok)
                {
                    request->timer.stop();
                    this->actionDeletedFromBackend(request->parameters.at(1).toString());
                    delete request;
                }
                else
                {
                    /// Request failed

//                    RESTRequest *newreq = new RESTRequest();
//                    m_backend->deleteAction(request->parameters.at(0).toULongLong(), request->parameters.at(1).toString(), newreq);
//                    QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
//                    newreq->timer.start();
//                    m_backendRequests.append(newreq);
//                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
                }
            break;

            case BackendRESTConnection::PutTag:
                if(ok)
                {
                    request->timer.stop();
                    delete request;
                }
                else
                {
                    /// Request failed

//                    RESTRequest *newreq = new RESTRequest();
//                    m_backend->putTag(request->parameters.at(0).toString(), request->parameters.at(1).toInt(), request->parameters.at(2).toFloat(), newreq);
//                    QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
//                    newreq->timer.start();
//                    m_backendRequests.append(newreq);
//                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
                }
            break;

            case BackendRESTConnection::PutNewTag:
                if(ok)
                {
                    request->timer.stop();
                    delete request;
                }
                else
                {
                    /// Request failed
//                    RESTRequest *newreq = new RESTRequest();
//                    m_backend->putNewTag(request->parameters.at(0).toString(), newreq);
//                    QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
//                    newreq->timer.start();
//                    m_backendRequests.append(newreq);
//                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
                }
            break;

            case BackendRESTConnection::GetAPTags:
            if(ok)
            {
                request->timer.stop();
                this->newTags(responseData);
                delete request;
            }
            else
            {
                /// Request failed
                /// We don't need to retry the request here, it will be automatically retried when m_backendTimer times out
                request->timer.stop();
                delete request;
            }
            break;

            case BackendRESTConnection::GetContent:
            if(ok)
            {
                request->timer.stop();
                /// Delete GetContentAction from the backend
                RESTRequest *newreq = new RESTRequest();
                /// The Action's ID is stored in the request parameters
                m_backend->deleteAction(m_apID, request->parameters.at(2).toString(), newreq);
                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
                newreq->timer.start();
                m_backendRequests.append(newreq);
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();

                this->newContent(responseData);
                delete request;
//                /// Reset m_pendingAction (if it's GetContentAction!)
//                if(m_pendingAction != NULL
//                        && m_pendingAction->type() == Action::ContentActionType && ((ContentAction*)(m_pendingAction))->contentActionType() == ContentAction::GetContentActionType)
//                {
//                    m_pendingAction->setDone(true);
//                    this->actionDone(m_pendingAction->actionID());
//                    m_pendingAction = NULL;

//                    this->newContent(responseData);
//                    this->actionHandler();
//                }
//                else
//                {
//                    /// WAT DO? :(
//                }
            }
            else
            {
//                RESTRequest *newreq = new RESTRequest();
//                m_backend->getContent(request->parameters.at(0).toULongLong(), request->parameters.at(1).toUInt(), newreq);
//                /// Add the Action ID to the request parameters as well so we can delete the Action in the response handler. The Action's ID is stored in the request parameters
//                newreq->parameters.append(request->parameters.at(2));
//                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
//                newreq->timer.start();
//                m_backendRequests.append(newreq);
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRESTConnection::PostAPEvent:
            if(ok)
            {
                request->timer.stop();
                delete request;
            }
            else
            {
//                RESTRequest *newreq = new RESTRequest();
//                m_backend->postAPEvent(request->parameters.at(0).toString(), (Client::EventType)request->parameters.at(1).toInt(),
//                                       request->parameters.at(2).toString(), request->parameters.at(3).toString(), newreq);
//                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
//                newreq->timer.start();
//                m_backendRequests.append(newreq);
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
            }
            break;

            case BackendRESTConnection::PostTagEvent:
            if(ok)
            {
                request->timer.stop();
                delete request;
            }
            else
            {
//                RESTRequest *newreq = new RESTRequest();
//                m_backend->postTagEvent(request->parameters.at(0).toString(), (Client::EventType)request->parameters.at(1).toInt(),
//                                       request->parameters.at(2).toString(), request->parameters.at(3).toString(), newreq);
//                QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
//                newreq->timer.start();
//                m_backendRequests.append(newreq);
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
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
        /// Send logger message to backend
        RESTRequest *request = new RESTRequest();

        /// @todo We must create out own logger message type/structure so we can get the tagID from the message. Also we need to send the event type in the logger message
//        m_backend->postTagEvent()
        m_backend->postAPEvent(QString::number(m_apID, 16), Client::NormalEvent, receivedMsg.payload(), "", request);

        QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
        request->timer.start();
        m_backendRequests.append(request);
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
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
    RESTRequest *request = new RESTRequest();

//    if(m_backend->deleteAction(m_apID, actionID, request))
//    {
//        m_backendRequests.append(request);
//    }
//    else
//    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Failed to send delete Action request";
//    }
    m_backend->deleteAction(m_apID, actionID, request);
    QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
    request->timer.start();
    m_backendRequests.append(request);
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
}

void ControllerCore::apActionDone(const QString &actionID, bool local)
{
    /// Reset m_pendingAction
    /// @todo What if the ActionID's don't match?! :O
    if(m_pendingAction->actionID() == actionID) m_pendingAction = NULL;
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
        this->logTagEvent(QString::number(m_apID, 16), Client::ErrorEvent, "A locally created AP Action has failed:" + failMessage, actionDetails);
    }
    else
    {
        this->logTagEvent(QString::number(m_apID, 16), Client::ErrorEvent, "An AP Action ID" + actionID + "has failed:" + failMessage, actionDetails);
    }
}

void ControllerCore::logTagEvent(const QString &targetID, Client::EventType eventType, const QString &message, const QString &details)
{
    RESTRequest *request = new RESTRequest();
    m_backend->postTagEvent(targetID, eventType, message, details, request);

    QObject::connect(request, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
    request->timer.start();
    m_backendRequests.append(request);
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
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
    /// @test Testing DASH7Server
//    QByteArray temp;
//    temp.append((char)0xFF);
//    temp.append((char)0x00);
//    temp.append((char)0xFF);
//    temp.append((char)0x00);
//    temp.append((char)0xFF);
//    temp.append((char)0x00);
//    if(m_server->createISF(0xA9, 0xFF, 8, 8))
//    if(m_server->writeToISF(0xA9, 0, temp))
//    if(m_server->readFromISF(0xA9, 0, 0, temp))
//    {
//        qDebug() << "JEEJEE" << temp;
//    }
//    else
//    {
//        qDebug() << "BUUBUU";
//    }

//    return;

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
    //    if(m_backend->getAction(m_apID, "1", request))      /// .../AP/APID/ActionQueue/1
    //    if(m_backend->getActions(m_apID, "0", request))     /// .../AP/APID/ActionQueue?min=0
    //    if(m_backend->getActions(m_apID, request))          /// .../AP/APID/ActionQueue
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
    if(!gettags)
    {
        RESTRequest *request = new RESTRequest();
        if(m_backend->getAPTags(QString::number(m_apID, 16).toUpper(), request))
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
}

void ControllerCore::updateRSSI(const QString &tagID, qint8 rssi)
{
//    RESTRequest *request = new RESTRequest();
    m_backend->putTagRSSIValue(tagID, rssi/*, request*/);
//    request->timer.start();
//    m_backendRequests.append(request);
}

void ControllerCore::updateTagStatus(const QString &tagID, qint8 rssi, float voltage)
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

void ControllerCore::retryRequest(RESTRequest *request)
{
    /// First we check if there is an ongoing REST request
    if(request->reply != NULL)
    {
        /// remove requestID dynamic property by setting an invalid QVariant
        request->reply->setProperty("RequestID", QVariant());

        if(request->reply->isRunning())
        {
            /// The request is running, abort it
            request->reply->abort();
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
            RESTRequest *newreq = new RESTRequest();
            m_backend->deleteAction(request->parameters.at(0).toULongLong(), request->parameters.at(1).toString(), newreq);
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
            RESTRequest *newreq = new RESTRequest();
            m_backend->putNewTag(request->parameters.at(0).toString(), newreq);
            QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
            newreq->timer.start();
            m_backendRequests.append(newreq);
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
        }
        break;

        case BackendRESTConnection::PutTag:
        {
            RESTRequest *newreq = new RESTRequest();
            m_backend->putTag(request->parameters.at(0).toString(), request->parameters.at(1).toInt(), request->parameters.at(2).toFloat(), newreq);
            QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
            newreq->timer.start();
            m_backendRequests.append(newreq);
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
        }
        break;

        case BackendRESTConnection::PutTagVoltage:
        {
            RESTRequest *newreq = new RESTRequest();
            m_backend->putTagVoltage(request->parameters.at(0).toString(), request->parameters.at(1).toFloat(), newreq);
            QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
            newreq->timer.start();
            m_backendRequests.append(newreq);
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
        }
        break;

        case BackendRESTConnection::PutTagRSSIValue:
        {
            RESTRequest *newreq = new RESTRequest();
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
            RESTRequest *newreq = new RESTRequest();
            m_backend->getContent(request->parameters.at(0).toULongLong(), request->parameters.at(1).toUInt(), newreq);
            QObject::connect(newreq, SIGNAL(requestTimedOut(RESTRequest*)), this, SLOT(retryRequest(RESTRequest*)));
            newreq->timer.start();
            m_backendRequests.append(newreq);
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current backend request count:" << m_backendRequests.count();
        }

        case BackendRESTConnection::PostAPEvent:
        {
            RESTRequest *newreq = new RESTRequest();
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
            RESTRequest *newreq = new RESTRequest();
            m_backend->postTagEvent(request->parameters.at(0).toString(), (Client::EventType)request->parameters.at(1).toInt(),
                                    request->parameters.at(2).toString(), request->parameters.at(3).toString(), newreq);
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

    /// Delete the old request object
//    request->reply->deleteLater();
//    request->deleteLater();
    delete request;
}
