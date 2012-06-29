#include "backendrestconnection.h"


BackendRESTConnection::BackendRESTConnection(QString server, /*QThread *backendThread,*/ quint64 apID, QObject *parent) :
    QObject(parent)
{
    m_requestID = 1;
//    m_apID = apID;
//    m_aqReply = NULL;
//    m_backendTimeoutCounter = 0;
    m_tokenRequestPending = false;
//    m_aqRequestPending = false;

//    m_retryRequests = new QList<RESTRequest>();
//    this->moveToThread(backendThread);
    m_network = new QNetworkAccessManager(this);
//    m_network->moveToThread(backendThread);
//    m_network->setParent(this);
    m_serverAddress = server;
//    QObject::connect(m_network, SIGNAL(finished(QNetworkReply *)), SLOT(requestFinished(QNetworkReply *)));
    QObject::connect(m_network, SIGNAL(authenticationRequired(QNetworkReply *, QAuthenticator *)), this,
                     SLOT(authenticationRequiredError(QNetworkReply *, QAuthenticator *)));

//    m_backendTimer = new QTimer(this);
//    /// Connect backend query timer's timeout slot
//    QObject::connect(m_backendTimer, SIGNAL(timeout()), this, SLOT(queryBackend()));
    /// Request an OAuth token
//    requestToken();
}

void BackendRESTConnection::requestToken(bool force)
{
    /// Check if there is already a pending token request
    if(m_tokenRequestPending)
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "There is a pending OAuth token request, aborting";
        return;
    }
    /// Forced request are done regardless of expiration time
    if(force)
    {
        if(m_tokenTimeStamp.time() > m_tokenTimeStamp.currentDateTime().time())
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Token has not expired yet";
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Time Left: " <<
                        (m_tokenTimeStamp.toTime_t() - m_tokenTimeStamp.currentDateTime().toTime_t()) << "seconds";
            return;
        }
    }

//    QNetworkRequest request(QUrl("https://tagcloud.accesscontrol.windows.net/WRAPv0.9/"));
//    QNetworkRequest request(QUrl("https://tagcloud.accesscontrol.windows.net/v2/OAuth2-13"));
    QNetworkRequest request(QUrl("https://agaidiac.accesscontrol.windows.net/v2/OAuth2-13"));
    request.setHeader(QNetworkRequest::ContentTypeHeader,"application/x-www-form-urlencoded");
//    QSslConfiguration config;
//    config.setProtocol(QSsl::SslV3);
    QByteArray data;
    QUrl values;

//    values.addQueryItem("wrap_name","APClient");
//    values.addQueryItem("wrap_password","APPassword");
//    values.addQueryItem("wrap_scope","http://localhost:81/APRestService.svc/AP");

    values.addQueryItem("grant_type","client_credentials");
    values.addQueryItem("client_id","APClient");
    values.addQueryItem("client_secret","APPassword");
    values.addQueryItem("scope", m_serverAddress
                        /* + "AP"*/
                        /*"http://localhost:81/APRestService.svc/AP"*/);

    data = values.encodedQuery();
    m_tokenRequestPending = true;
    QNetworkReply *reply = m_network->post(request,data);
    connect(reply,SIGNAL(finished()),this,SLOT(receivedToken()));

    //tokenReady emitted from receivedToken() slot
//    if(caller == "GET") {
//        connect(this,SIGNAL(tokenReady()),this,SLOT(httpGetButtonSlot()));
//    } else if (caller == "POST") {
//        connect(this,SIGNAL(tokenReady()),this,SLOT(httpPostButtonSlot()));
//    }
}

void BackendRESTConnection::receivedToken()
{
    m_tokenRequestPending = false;
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    /// Check for http errors
    if(reply->error() != QNetworkReply::NoError)
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error while requesting new OAuth token:" << reply->errorString() << "HTTP Status Code: " <<
                    reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toString();
        /// @todo try again?
        return;
    }

//    /// read and decode the reply
//    QString str(QUrl::fromPercentEncoding(reply->readAll()));
    QString str(reply->readAll());

//    if(str.contains("wrap_access_token=", Qt::CaseSensitive))
    if(str.contains("access_token\":", Qt::CaseSensitive))
    {
        m_token = str;

        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Token received" << m_token;

        /// split string to get other data out (epoch time, etc..)
        QStringList list = str.split("&");

        foreach(QString s, list)
        {
//            if(s.contains("wrap_access_token=", Qt::CaseSensitive))
//            {
//                /// Header sent with GET/POST/... for Authorization with WCF service
//                /// Modify string in order to comply with SWTModule implementation
//                m_header = m_token.remove(m_token.lastIndexOf("wrap_access_token_expires_in") - 1, m_token.length());
//                m_header.replace("wrap_access_token=","WRAP access_token=\"");
//                m_header.append('"');


//            }
            if(s.contains("ExpiresOn=",Qt::CaseSensitive))
            {
                /// get epoch time of when Token expires
//                m_tokenEpochStamp = s.remove("ExpiresOn=");
                m_tokenTimeStamp.setTime_t((s.remove("ExpiresOn=")).toInt());
//                timeStampLabel->setText("Token expires on: "+m_tokenTimeStamp.time().toString());
            }
        }/// end foreach
//        emit tokenReady(); /// Send token to whoever requested it
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Erroneous token received" << str;
    }
}

bool BackendRESTConnection::isReplyOK(QNetworkReply *reply, QNetworkAccessManager::Operation operation)
{
    /// Check the request type
    if(reply->operation() != operation)
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Wrong request type.";
        return false;
    }

    int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

    /// Check if there was something wrong with the authentication (OAuth token expired)
    if(status == 401)
    {
        requestToken(true);
//        return false;
    }

    /// Check error
    if(reply->error() > 0)
    {
        /// Don't print ActionQueue not found errors
//        if((RESTRequestTypes)reply->property("RequestType").toInt() != GetAPActionQueue && status == 404)
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error" << reply->errorString() << ", HTTP status code" << status;
        }
        return false;
    }

//    /// Check if the reply contains the "RequestType" dynamic property name set in the request method
//    /// @note replies should always contain this, this might be unnecessary
//    if(!reply->dynamicPropertyNames().contains("RequestType"))
//    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. RequestType property name not found in reply object!";
//        return false;
//    }


    if(status >= 200 && status <= 226)  //Success
    {
        return true;
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Request failed. HTTP Status code:" << status;
        return false;
    }
}

void BackendRESTConnection::getRequestFinished()
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Get request response received";
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    QJson::Parser jsonParser;
    QVariant responseData;
    QByteArray temp = reply->readAll();

    /// Check if the request was successful
    if(isReplyOK(reply, QNetworkAccessManager::GetOperation))
    {
        bool ok;
//        temp = reply->readAll();
        /// @note unCompressResponse only returns true at the moment
        if(!unCompressResponse(temp)) return;
        /// Parse response data into a QVariant object
        responseData = jsonParser.parse(temp, &ok);
        if(ok)
        {
            emit response(true, reply->property("RequestID").toUInt(), responseData);
            return;
        }
        else
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "An error occurred during parsing a response from the backend on line "
                                                                                << QString::number(jsonParser.errorLine()) << jsonParser.errorString();
        }
    }
    /// Error occurred
    qDebug() << temp;
    emit response(false, reply->property("RequestID").toUInt(), responseData);
}

//    bool replyOK = isReplyOK(reply, QNetworkAccessManager::GetOperation);
//    emit

//    if(replyOK)
//    {
////        return;
////    }
//        bool ok;

//        temp = reply->readAll();
//        /// @note unCompressResponse only returns true at the moment
//        if(!unCompressResponse(temp)) return;
//        /// Parse response data into a QVariant object
////        QByteArray test = reply->readAll();
//        response = jsonParser.parse(temp, &ok);
//        if(!ok)
//        {
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "An error occurred during parsing a response from the backend on line "
//                                                                                << QString::number(jsonParser.errorLine()) << jsonParser.errorString();
////            return;
//        }
//    }
//    /// Check what was the request that we made
//    switch((RESTRequestTypes)reply->property("RequestType").toInt())
//    {
//        case GetAPSettings:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "GetAPSettings response parsing not implemented yet";
//        break;

//        case GetAPActionIDList:
//        {
//            if(!replyOK) return;
////        qDebug() << test;
////            /// Reset backend timer just in case
////            this->startBackendTimer();
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "New Action ID list received";
//            QMap<QString, QString> actionIDList;

//            QVariantList actions = response.toMap().value("Actions").toList();

//            foreach(QVariant action, actions)
//            {
//                actionIDList.insertMulti(action.toMap().value("TargetDeviceID").toString(), action.toMap().value("ActionID").toString());
//            }

//            emit newActionIDList(actionIDList);

////            emit newActionListJSON(response);

////            QVariantList apActions    = response.toMap().value("APAction").toList();
////            QVariantList isfbWriteActions  = response.toMap().value("ISFBWriteAction").toList();
////            QVariantList imageChangeActions = response.toMap().value("ImageChangeAction").toList();
////            QVariantList contentActions = response.toMap().value("ContentAction").toList();
////            QList<Action*> actionList;

////            if(isfbWriteActions.size() > 0)
////            {
////                foreach(QVariant action, isfbWriteActions)
////                {
////                    actionList.append(new ISFBWriteAction(action.toMap()));
////                }
////            }

////            if(imageChangeActions.size() > 0)
////            {
////                foreach(QVariant action, imageChangeActions)
////                {
////                    actionList.append(new ImageChangeAction(action.toMap()));
////                }
////            }

////            if(contentActions.size() > 0)
////            {
////                foreach(QVariant action, contentActions)
////                {
////                    switch(action.toMap().value("ContentType").toInt())
////                    {
////                        /// Show screen
////                        case 0:
////                        actionList.append(new ScreenShowAction(action.toMap()));
////                        break;

////                        /// Upload screen
////                        case 1:
////                        actionList.append(new ScreenUploadAction(action.toMap()));
////                        break;

////                        /// Upload text
////                        case 2:
////                        actionList.append(new TextUploadAction(action.toMap()));
////                        break;

////                        /// Upload image
////                        case 3:
////                        actionList.append(new ImageUploadAction(action.toMap()));
////                        break;

////                        /// Upload layout
////                        case 4:
////                        actionList.append(new LayoutUploadAction(action.toMap()));
////                        break;

////                        /// Upload image placeholder
////                        case 5:
////                        actionList.append(new ImagePlaceholderUploadAction(action.toMap()));
////                        break;

////                        /// Upload text placeholder
////                        case 6:
////                        actionList.append(new TextPlaceholderUploadAction(action.toMap()));
////                        break;

////                        /// Upload font
////                        case 7:
////                        actionList.append(new FontUploadAction(action.toMap()));
////                        break;

////                        /// Delete content
////                        case 8:
////                        actionList.append(new ContentDeleteAction(action.toMap()));
////                        break;

////                        default:
////                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Erroneus or unsupported Content Action Content type found";
////                        break;
////                    }
////                    actionList.append(new ImageChangeAction(action.toMap()));
////                }
////            }

////            /// Only emit signal if there are actions in the list and the signal is connected
////            /// Signal receivers are checked because the list won't be deleted if signal is disconnected! (LOL BAD DESIGN!)
////            if(!actionList.isEmpty()/* &&  QObject::receivers(SIGNAL(newActionList(QList<Action*>*))) > 0 */)
////            {
////                emit newActionList(actionList);
////                /// List will (/should!) be deleted in the receiving slot
////            }
////            else
////            {
////                /// List empty or signal disconnected, delete list here
////                delete actionList;
////            }
//        }
//        break;

//        case GetAction:

////            qDebug() << test;
//            /// Remove request from the pending requests list whether it failed or not
//            /// Get Action requests are stored in the m_pendingRequests list only to prevent downloading the same action more than once
//            for(int i = 0; i < m_pendingRequests.length(); i++)
//            {
//                if(m_pendingRequests.at(i)->operation   == QNetworkAccessManager::GetOperation &&
//                   m_pendingRequests.at(i)->requestType == BackendRESTConnection::GetAction  &&
//                   m_pendingRequests.at(i)->url         == reply->request().url() &&
//                   m_pendingRequests.at(i)->parameters  == reply->property("Parameters").toList())
//                {
//                    delete m_pendingRequests.takeAt(i);
//                    break;  /// There shouldn't be duplicate entries in the list
//                }
//            }
//            if(replyOK)
//            {
//                emit newActionJSON(response);
//            }

//        break;

//        case GetDefaultTagParameters:
//        {
//            if(!replyOK) return;

//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Default tag parameters received";
//            QHash<QString, QHash<int, QByteArray> > *defaultTagParametersTable = new QHash<QString, QHash<int, QByteArray> >();

//            QVariantMap temp = response.toMap();
//            foreach (QString deviceType, temp.keys())
//            {
//                QHash<int, QByteArray> tempList;
//                QVariantMap device = temp.value(deviceType).toMap();
//                foreach(QString key, device.keys())
//                {
//                    if(key == "Type")
//                        continue;   /// We do nothing with the Type value

//                    /// Key was a fileID ("ISFB0xXX", where XX is the id in hex)

//                    /// Decode the base64 file data in to a temporary QByteArray
//                    QByteArray ba = QByteArray::fromBase64(device.value(key).toByteArray());
//                    bool ok = false;
//                    int index = key.right(2).toInt(&ok, 16); /// use last digits in ISFB0xXX as index for the list
//                    /// Check if hex to dec conversion was successful
//                    if(ok)
//                    {
//                        /// Insert filedata to hashtable
//                        tempList.insert(index, ba);
//                    }
//                }
//                defaultTagParametersTable->insertMulti(deviceType, tempList);
//            }


////            QMap<QString, QVariant> BC = response.toMap()["BC"].toMap();
////            QMap<QString, QVariant> TT = response.toMap()["TT"].toMap();


////            QList<QByteArray> BClist;
////            QList<QByteArray> TTlist;

////            if(BC.size() > 0)
////            {
////                QHash<int, QByteArray> BClist;
////                foreach(QString key, BC.keys())
////                {
////                    if(key == "Type")
////                        continue;

////                    QByteArray ba = QByteArray::fromBase64(BC.value(key).toByteArray());
////                    int index = BC.value(key).toString().right(2).toInt(NULL, 16); /// use last digits in ISFB0x01 as index for the list
////                    BClist.insert(index, ba);
////                    //qDebug() << "key: " << key;
////                    //qDebug() << "value: " << BC.value(key).toString();
////                }
////                defaultTagParametersTable.insertMulti("BC",BClist);
////            }

////            if(TT.size() > 0)
////            {
////                QHash<int, QByteArray> TTlist;
////                foreach(QString key, TT.keys())
////                {
////                    if(key == "Type")
////                        continue;

////                    QByteArray ba = QByteArray::fromBase64(TT.value(key).toByteArray());
////                    int index = TT.value(key).toString().right(2).toInt(NULL, 16);
////                    TTlist.insert(index,ba);
////                    //qDebug() << "key: " << key;
////                    //qDebug() << "value: " << TT.value(key).toString();
////                }
////                defaultTagParametersTable.insertMulti("TT",TTlist);
////            }

//            /// Only emit signal if the table isn't empty and the signal is connected
//            /// Signal receivers are checked because the table won't be deleted if the signal is disconnected! (LOL BAD DESIGN!)
//            if(!defaultTagParametersTable->isEmpty() &&  QObject::receivers(SIGNAL(defaultTagParameters(QHash<QString,QHash<int,QByteArray> >*))) > 0)
//            {
//                emit defaultTagParameters(defaultTagParametersTable);
//                /// Table will(/should!) be deleted in the receiving slot
//            }
//            else
//            {
//                /// Table empty or signal disconnected, delete table here
//                delete defaultTagParametersTable;
//            }
//        }
//        break;

//        case GetContent:
//        /// Remove request from the pending requests list whether it failed or not
//        for(int i = 0; i < m_pendingRequests.length(); i++)
//        {
//            if(m_pendingRequests.at(i)->operation   == QNetworkAccessManager::GetOperation &&
//               m_pendingRequests.at(i)->requestType == BackendRESTConnection::GetContent  &&
//               m_pendingRequests.at(i)->url         == reply->request().url() &&
//               m_pendingRequests.at(i)->parameters  == reply->property("Parameters").toList())
//            {
//                delete m_pendingRequests.takeAt(i);
//                break;  /// There shouldn't be duplicate entries in the list
//            }
//        }

//        if(replyOK)
//        {
//            emit newContent(response);
//        }
//        break;

//        case GetRules:
//        if(!replyOK) return;
//        emit newRules(response);
//        break;

//        case GetAPMeta:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "GetAPMeta response parsing not implemented yet";
//        break;

//        case GetTagLocation:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "GetTagLocation response parsing not implemented yet";
//        break;

//        default:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown response received from REST";
//        break;
//    }
//}

void BackendRESTConnection::putRequestFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    /// Check if the request was successful
    bool replyOK = isReplyOK(reply, QNetworkAccessManager::PutOperation);

    emit response(replyOK, reply->property("RequestType").toUInt());

//    /// Check what was the request that we made
//    switch((RESTRequestTypes)reply->property("RequestType").toInt())
//    {
//        case PutTagRSSIValue:
////                    qDebug() << "RSSI value PUT successful";
//        break;

//        case PutTagVoltage:
////                    qDebug() << "Voltage value PUT successful";
//        break;

//        case PutTag:
//        {
//            RESTRequest *request = NULL;
//            /// Remove request from the pending requests list
//            for(int i = 0; i < m_pendingRequests.length(); i++)
//            {
//                if(m_pendingRequests.at(i)->operation   == QNetworkAccessManager::PutOperation &&
//                   m_pendingRequests.at(i)->requestType == BackendRESTConnection::PutTag  &&
//                   m_pendingRequests.at(i)->url         == reply->request().url() &&
//                   m_pendingRequests.at(i)->parameters  == reply->property("Parameters").toList())
//                {
//                    request = m_pendingRequests.takeAt(i);
//                    break;  /// There shouldn't be duplicate entries in the list
//                }
//            }

//            /// Check if the request was successful
//            if(isReplyOK(reply, QNetworkAccessManager::PutOperation))
//            {
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Tag status data PUT successful";
//                /// Delete request struct
//                delete request;
//            }
//            else
//            {
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Tag status data PUT failed";
//                /// In some error cases we don't want to retry the request
//                /// @todo Find out all these error cases!
//                /// @note 400 == Bad Request
//                if(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 400 && reply->dynamicPropertyNames().contains("Parameters"))
//                {
//                    /// Request failed, add it to the failed requests list
//                    m_failedRequests.append(request);
//                }
//                else
//                {
//                    delete request;
//                }
//            }
//        }
//        break;

//        case PutNewTag:
//        {
//            RESTRequest *request = NULL;
//            /// Remove request from the pending requests list
//            for(int i = 0; i < m_pendingRequests.length(); i++)
//            {
//                if(m_pendingRequests.at(i)->operation   == QNetworkAccessManager::PutOperation &&
//                   m_pendingRequests.at(i)->requestType == BackendRESTConnection::PutNewTag  &&
//                   m_pendingRequests.at(i)->url         == reply->request().url() &&
//                   m_pendingRequests.at(i)->parameters  == reply->property("Parameters").toList())
//                {
//                    request = m_pendingRequests.takeAt(i);
//                    break;  /// There shouldn't be duplicate entries in the list
//                }
//            }

//            /// Check if the request was successful
//            if(isReplyOK(reply, QNetworkAccessManager::PutOperation))
//            {
//                /// Delete request struct
//                delete request;
//            }
//            else
//            {
//                /// In some error cases we don't want to retry the request
//                /// @todo Find out all these error cases!
//                /// @note 400 == Bad Request
//                if(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 400 && reply->dynamicPropertyNames().contains("Parameters"))
//                {
//                    /// Request failed, add it to the failed requests list
//                    m_failedRequests.append(request);
//                }
//                else
//                {
//                    delete request;
//                }
//            }
//        }
//        break;

//        default:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown response received from REST";
//        break;
//    }
}

void BackendRESTConnection::postRequestFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    /// Check if the request was successful
    bool replyOK = isReplyOK(reply, QNetworkAccessManager::PostOperation);

    emit response(replyOK, reply->property("RequestID").toUInt());


//    /// Check what was the request that we made
//    switch((RESTRequestTypes)reply->property("RequestType").toInt())
//    {
//        case PostAPAlert:
//        break;



//        default:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown response received from REST";
//        break;
//    }
}

void BackendRESTConnection::deleteRequestFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    /// Check if the request was successful
    bool replyOK = isReplyOK(reply, QNetworkAccessManager::DeleteOperation);

    emit response(replyOK, reply->property("RequestID").toUInt());
//    /// Check if the request was successful
//    if(!isReplyOK(reply, QNetworkAccessManager::DeleteOperation))
//    {
//        return;
//    }

//    /// Check what was the request that we made
//    switch((RESTRequestTypes)reply->property("RequestType").toInt())
//    {
//        case DeleteAPAction:
//        {
//            RESTRequest *request = NULL;
//            /// Remove request from the pending requests list
//            for(int i = 0; i < m_pendingRequests.length(); i++)
//            {
//                if(m_pendingRequests.at(i)->operation   == QNetworkAccessManager::DeleteOperation &&
//                   m_pendingRequests.at(i)->requestType == BackendRESTConnection::DeleteAPAction  &&
//                   m_pendingRequests.at(i)->url         == reply->request().url() &&
//                   m_pendingRequests.at(i)->parameters.at(0)  == reply->property("ActionID"))
//                {
//                    request = m_pendingRequests.takeAt(i);
//                    break;  /// There shouldn't be duplicate entries in the list
//                }
//            }

//            /// Check if the request was successful
//            if(isReplyOK(reply, QNetworkAccessManager::DeleteOperation))
//            {
//    //            /// Delete Action from retry requests list
//    //            for(int i = 0; i < m_failedRequests.length(); i++)
//    //            {
//    //                if(m_failedRequests.at(i)->operation   == QNetworkAccessManager::DeleteOperation &&
//    //                   m_failedRequests.at(i)->requestType == BackendRESTConnection::DeleteAPAction  &&
//    //                   m_failedRequests.at(i)->url         == reply->request().url() &&
//    //                   m_failedRequests.at(i)->data        == reply->property("ActionID").toString())
//    //                {
//    //                    delete m_failedRequests.takeAt(i);
//    //                    break;  /// There shouldn't be duplicate entries in the list
//    //                }
//    //            }

//                /// Delete request struct
//                delete request;

//    //            m_doneActionsList.removeAll(reply->property("ActionID").toString());
//                emit actionDeletedFromBackend(reply->property("ActionID").toString());
//            }
//            else
//            {
//                if(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 404)
//                {
//                    /// Action not found from backend (probably deleted manually?)
//    //                /// Delete it from done actions list
//    //                m_doneActionsList.removeAll(reply->property("ActionID").toString());
//    //                /// Delete request from retry requests list
//    //                for(int i = 0; i < m_failedRequests.length(); i++)
//    //                {
//    //                    if(m_failedRequests.at(i)->operation   == QNetworkAccessManager::DeleteOperation &&
//    //                       m_failedRequests.at(i)->requestType == BackendRESTConnection::DeleteAPAction  &&
//    //                       m_failedRequests.at(i)->url         == reply->request().url() &&
//    //                       m_failedRequests.at(i)->data        == reply->property("ActionID").toString())
//    //                    {
//    //                        delete m_failedRequests.takeAt(i);
//    //                        break;  /// There shouldn't be duplicate entries in the list
//    //                    }
//    //                }
//                    /// Delete request struct
//                    delete request;

//                    /// Remove action from tag queue
//                    emit actionDeletedFromBackend(reply->property("ActionID").toString());
//                }
//                else
//                {
//    //                /// Not necessary anymore because m_doneActionsList was moved to this class
//    //                /// Delete failed for some reason, inform BackendCommunicationHandler to try again
//    //                emit deleteActionFailed(reply->property("ActionID").toString());
//                    /// Request failed, add it to the failed requests list
//                    m_failedRequests.append(request);
//                }
//            }
//        }
//        break;

//        case DeleteAPActionQueue:
//        /// @deprecated Actions are deleted one by one
//        break;

//        default:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown RequestType property found in reply object!";
//        break;
//    }
}


void BackendRESTConnection::authenticationRequiredError(QNetworkReply */*reply*/, QAuthenticator */*authenticator*/)
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Authentication required to the backend server.";
    /// @todo requestToken() ?
}

inline bool BackendRESTConnection::newRequest(QNetworkRequest &request, QUrl url)
{
    if(m_tokenTimeStamp.time() < m_tokenTimeStamp.currentDateTime().time())
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Token expired, requesting a new one";
        requestToken();
        return false;
    }
    request.setRawHeader("Authorization",m_token.toAscii());
    request.setUrl(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "New backend request. URL:" << url.toString();
    return true;
}

BackendRESTConnection::RESTRequest *BackendRESTConnection::putAP(quint64 apID)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::PutAP;
    temp->parameters.append(QVariant(apID));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;

    if(newRequest(request, QUrl(m_serverAddress + "/AP")))
    {
    //        return temp;

        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        QByteArray json = ("{ \"AP\" : " + QString::number(apID, 16).toUpper() + "}").toAscii();

        reply = m_network->put(request, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
        /// Set Request ID property type for response parsing
        reply->setProperty("RequestID", QVariant(temp->requestID));
    //    /// Set request type to make response parsing easier
    //    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutAPSettings));
    }
    return temp;
}

BackendRESTConnection::RESTRequest *BackendRESTConnection::putAPSettings(quint64 apID, const QByteArray &settings)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::PutAPSettings;
    temp->parameters.append(QVariant(apID));
    temp->parameters.append(QVariant(settings));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;
    if(newRequest(request, QUrl(m_serverAddress + "/AP/" + QString::number(apID, 16).toUpper() + "/Settings")))
    {
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->put(request, settings);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
        /// Set Request ID property type for response parsing
        reply->setProperty("RequestID", QVariant(temp->requestID));
//        /// Set request type to make response parsing easier
//        reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutAPSettings));
    }
    return temp;
}

BackendRESTConnection::RESTRequest *BackendRESTConnection::getAPSettings(quint64 apID)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::GetAPSettings;
    temp->parameters.append(QVariant(apID));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;
    if(newRequest(request, QUrl(m_serverAddress + "/AP/" + QString::number(apID, 16).toUpper() + "/Settings")))
    {
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->get(request);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Set Request ID property type for response parsing
        reply->setProperty("RequestID", QVariant(temp->requestID));
    //    /// Set request type to make response parsing easier
    //    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetAPSettings));
    }
    return temp;
}

BackendRESTConnection::RESTRequest *BackendRESTConnection::getAPActionIDList(quint64 apID)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::GetAPActionIDList;
    temp->parameters.append(QVariant(apID));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;
    if(newRequest(request, QUrl(m_serverAddress + "/AP/" + QString::number(apID, 16).toUpper() + "/ActionQueue")))
    {
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->get(request);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Set Request ID property type for response parsing
        reply->setProperty("RequestID", QVariant(temp->requestID));
//    /// Set request type to make response parsing easier
//    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetAPActionIDList));
//    connect(reply, SIGNAL(error(QNetworkReply::NetworkError)), this, SLOT(requestError(QNetworkReply::NetworkError)));
//    connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(requestSslError(QList<QSslError>)));
    }
    return temp;
}

BackendRESTConnection::RESTRequest *BackendRESTConnection::getAction(quint64 apID, const QString &actionID)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::GetAction;
    temp->parameters.append(QVariant(apID));
    temp->parameters.append(QVariant(actionID));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;
    if(newRequest(request, QUrl(m_serverAddress + "/AP/" + QString::number(apID, 16).toUpper() + "/ActionQueue/" + actionID)))
    {

//    RESTRequest *temp = new RESTRequest;
//    temp->parameters.append(QVariant(actionID));
//    temp->operation = QNetworkAccessManager::GetOperation;
//    temp->requestType = BackendRESTConnection::GetAction;
//    temp->url = QUrl(m_serverAddress + "/AP/" + QString::number(m_apID, 16).toUpper() + "/ActionQueue/" + actionID);

//    if(!isRequestInList(temp, m_pendingRequests))
//    {
//        /// request not in the list, add it

//        m_pendingRequests.append(temp);
//    }
//    else
//    {
//        /// Request already pending, return
//        delete temp;
//        return true;
//    }
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->get(request);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        connect(reply, SIGNAL(downloadProgress(qint64,qint64)), this, SLOT(downloadProgress(qint64, qint64)));
        /// Set Request ID property type for response parsing
        reply->setProperty("RequestID", QVariant(temp->requestID));
//        /// Set request type to make response parsing easier
//        reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetAction));
//        reply->setProperty("Parameters", QVariant(temp->parameters));
    }
    return temp;
}

BackendRESTConnection::RESTRequest *BackendRESTConnection::getActions(quint64 apID, const QString &minActionID)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::GetActions;
    temp->parameters.append(QVariant(apID));
    temp->parameters.append(QVariant(minActionID));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;
    if(newRequest(request, QUrl(m_serverAddress + "/AP/" + QString::number(apID, 16).toUpper() + "/ActionQueue?min=" + minActionID)))
    {
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->get(request);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        connect(reply, SIGNAL(downloadProgress(qint64,qint64)), this, SLOT(downloadProgress(qint64, qint64)));
        /// Set Request ID property type for response parsing
        reply->setProperty("RequestID", QVariant(temp->requestID));
    }
    return temp;
}

BackendRESTConnection::RESTRequest *BackendRESTConnection::deleteAction(quint64 apID, const QString &actionID)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::DeleteAPAction;
    temp->parameters.append(QVariant(apID));
    temp->parameters.append(QVariant(actionID));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

//    /// Add action to done actions queue (if not there already)
//    /// @todo Should the Action be instead added to the list in the request finished slot if the request fails?
//    if(!m_doneActionsList.contains(actionID))
//    {
//        m_doneActionsList.append(actionID);
////        return true;
//    }


    QNetworkRequest request;
    QNetworkReply *reply;

//    RESTRequest *temp = new RESTRequest;
//    temp->parameters.append(QVariant(actionID));
//    temp->operation = QNetworkAccessManager::DeleteOperation;
//    temp->requestType = BackendRESTConnection::DeleteAPAction;
//    temp->url = QUrl(m_serverAddress + "/AP/" + QString::number(apID, 16).toUpper() + "/ActionQueue/" + actionID);

//    if(!newRequest(request, temp->url))
    if(newRequest(request, QUrl(m_serverAddress + "/AP/" + QString::number(apID, 16).toUpper() + "/ActionQueue/" + actionID)))
    {
//        /// Token has expired
//        /// Add request to failed requests list for later retrial
//        if(!isRequestInList(temp, m_failedRequests))
//        {
//            /// Request not in the list, add it
//            m_failedRequests.append(temp);
//        }
//        else
//        {
//            delete temp;
//        }

//        return false;
//    }
//    else
//    {
//        if(!isRequestInList(temp, m_pendingRequests))
//        {
//            /// delete request not in the list, add it
//            m_pendingRequests.append(temp);
//        }
//        else
//        {
//            /// Request already pending, return
//            delete temp;
//            return true;
//        }
//    }
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->deleteResource(request);
        connect(reply,SIGNAL(finished()),this,SLOT(deleteRequestFinished()));
//        /// Set request type, AP ID & Action ID to make response parsing easier
//        reply->setProperty("RequestType", QVariant(BackendRESTConnection::DeleteAPAction));
        /// Set Request ID property type for response
        reply->setProperty("RequestID", QVariant(temp->requestID));
    //    reply->setProperty("APID", QVariant(apID));
//        /// This is used to delete the correct request from the m_pendingRequests list
//        reply->setProperty("ActionID", QVariant(actionID));
    }
    return temp;
}

//bool BackendRESTConnection::deleteAPAction(const QString &actionID)
//{
//    QNetworkRequest request;
//    QNetworkReply *reply;

//    RESTRequest *temp = new RESTRequest;
//    temp->parameters.append(QVariant(actionID));
//    temp->operation = QNetworkAccessManager::DeleteOperation;
//    temp->requestType = BackendRESTConnection::DeleteAPAction;
//    temp->url = QUrl(m_serverAddress + "/AP/" + QString::number(m_apID, 16).toUpper() + "/ActionQueue/" + actionID);

//    if(!newRequest(request, temp->url))
//    {
//        /// Token has expired
//        /// Add request to failed requests list for later retrial
//        if(!isRequestInList(temp, m_failedRequests))
//        {
//            /// Request not in the list, add it
//            m_failedRequests.append(temp);
//        }
//        else
//        {
//            delete temp;
//        }

//        return false;
//    }
//    else
//    {
//        if(!isRequestInList(temp, m_pendingRequests))
//        {
//            /// delete request not in the list, add it
//            m_pendingRequests.append(temp);
//        }
//        else
//        {
//            /// Request already pending, return
//            delete temp;
//            return true;
//        }
//    }

//    reply = m_network->deleteResource(request);
//    connect(reply,SIGNAL(finished()),this,SLOT(deleteRequestFinished()));
//    /// Set request type, AP ID & Action ID to make response parsing easier
//    reply->setProperty("RequestType", QVariant(BackendRESTConnection::DeleteAPAction));
////    reply->setProperty("APID", QVariant(apID));
//    reply->setProperty("ActionID", QVariant(actionID));
//    return true;
//}

// /// @deprecated Actions are deleted one by one
//bool BackendRESTConnection::deleteAPActionQueue(quint64 apID)
//{
//    QNetworkRequest request;
//    QNetworkReply *reply;
//    if(!newRequest(request, QUrl(m_serverAddress + "/AP/" + QString::number(apID) + "/ActionQueue")))
//    {
//        /// Token has expired
//        return false;
//    }

//    reply = m_network->deleteResource(request);
//    connect(reply,SIGNAL(finished()),this,SLOT(deleteRequestFinished()));
//    /// Set request type to make response parsing easier
//    reply->setProperty("RequestType", QVariant(BackendRESTConnection::DeleteAPActionQueue));
//    return true;
//}

BackendRESTConnection::RESTRequest *BackendRESTConnection::getDefaultTagParameters(quint64 apID)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::GetDefaultTagParameters;
    temp->parameters.append(QVariant(apID));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;
    if(newRequest(request, QUrl(m_serverAddress + "/AP/" + QString::number(apID, 16).toUpper() + "/DefaultTagParameters")))
    {
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->get(request);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Set Request ID property type for response
        reply->setProperty("RequestID", QVariant(temp->requestID));
//    /// Set request type to make response parsing easier
//    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetDefaultTagParameters));
    }
    return temp;
}

BackendRESTConnection::RESTRequest *BackendRESTConnection::postAPAlert(quint64 apID/* alert */)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::PostAPAlert;
    temp->parameters.append(QVariant(apID));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;
    QByteArray json = "{ \"Alert\" : \"0\"}";
    if(newRequest(request, QUrl(m_serverAddress + "/AP/" + QString::number(apID, 16).toUpper() + "/Alert")))
    {
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->post(request, json);
        connect(reply,SIGNAL(finished()),this,SLOT(postRequestFinished()));
        /// Set Request ID property type for response
        reply->setProperty("RequestID", QVariant(temp->requestID));
//    /// Set request type to make response parsing easier
//    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PostAPAlert));
    }
    return temp;
}

BackendRESTConnection::RESTRequest *BackendRESTConnection::getAPMeta(quint64 apID)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::GetAPMeta;
    temp->parameters.append(QVariant(apID));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;
    if(!newRequest(request, QUrl(m_serverAddress + "/AP/" + QString::number(apID, 16).toUpper() + "/Meta")))
    {
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->get(request);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Set Request ID property type for response
        reply->setProperty("RequestID", QVariant(temp->requestID));
//        /// Set request type to make response parsing easier
//        reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetAPMeta));
    }
    return temp;
}

BackendRESTConnection::RESTRequest *BackendRESTConnection::putNewTag(quint64 tagID)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::PutNewTag;
    temp->parameters.append(QVariant(tagID));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;

    QByteArray json = ("{ \"ID\" : " + QString::number(tagID, 16).toUpper() + "}").toAscii();

    if(newRequest(request, QUrl(m_serverAddress + "/Tag")))
    {
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->put(request, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
        /// Set Request ID property type for response
        reply->setProperty("RequestID", QVariant(temp->requestID));
//    /// Set request type to make response parsing easier
//    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutNewTag));
//    /// Set data property to enable request deletion when done
//    reply->setProperty("Parameters", QVariant(temp->parameters));
    }
    return temp;
}

BackendRESTConnection::RESTRequest *BackendRESTConnection::putTag(quint64 tagID, qint8 rssi, float voltage)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::PutTag;
    temp->parameters.append(QVariant(tagID));
    temp->parameters.append(QVariant(rssi));
    temp->parameters.append(QVariant(voltage));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;

    QByteArray json = ("{ \"Voltage\" : " + QString::number(voltage) +
                       ", \"Rssi\" : " + QString::number(rssi) + "}").toAscii();


    if(newRequest(request, QUrl(m_serverAddress + "/Tag/" + QString::number(tagID, 16).toUpper())))
    {
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->put(request, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
        /// Set Request ID property type for response
        reply->setProperty("RequestID", QVariant(temp->requestID));
//    /// Set request type to make response parsing easier
//    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutTag));
//    /// Set data property to enable request deletion when done
//    reply->setProperty("Parameters", QVariant(temp->parameters));
    }
    return temp;
}

BackendRESTConnection::RESTRequest *BackendRESTConnection::putTagVoltage(quint64 tagID, float voltage)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::PutTagVoltage;
    temp->parameters.append(QVariant(tagID));
    temp->parameters.append(QVariant(voltage));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;
//    if(!newRequest(request, QUrl(m_serverAddress + "/Tag/" + QString::number(tagID, 16) + "/Voltage")))
//    {
//        /// Token has expired
//        return false;
//    }

    QByteArray json = ("{ \"Voltage\" : " + QString::number(voltage) + "}").toAscii();

    if(newRequest(request, QUrl(m_serverAddress + "/Tag/" + QString::number(tagID, 16) + "/Voltage")))
    {
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->put(request, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
        /// Set Request ID property type for response
        reply->setProperty("RequestID", QVariant(temp->requestID));
//        /// Set request type to make response parsing easier
//        reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutTagVoltage));
//        /// Set data property to enable request deletion when done
//        reply->setProperty("Parameters", QVariant(temp->parameters));
    }
    return temp;
}

BackendRESTConnection::RESTRequest *BackendRESTConnection::putTagRSSIValue(quint64 tagID, qint8 rssi)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::PutTagRSSIValue;
    temp->parameters.append(QVariant(tagID));
    temp->parameters.append(QVariant(rssi));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;
//    if(!newRequest(request, QUrl(m_serverAddress + "/Tag/" + QString::number(tagID, 16).toUpper() + "/RSSI")))
//    {
//        /// Token has expired
//        return false;
//    }

    QByteArray json = ("{ \"Rssi\" : " + QString::number(rssi) + "}").toAscii();

    if(newRequest(request, QUrl(m_serverAddress + "/Tag/" + QString::number(tagID, 16).toUpper() + "/RSSI")))
    {
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->put(request, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
        /// Set Request ID property type for response
        reply->setProperty("RequestID", QVariant(temp->requestID));
//        /// Set request type to make response parsing easier
//        reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutTagRSSIValue));
//        /// Set data property to enable request deletion when done
//        reply->setProperty("Parameters", QVariant(temp->parameters));
    }
    return temp;
}

//BackendRESTConnection::RESTRequest *BackendRESTConnection::getTagLocation(quint64 tagID)
//{
//    QNetworkRequest request;
//    QNetworkReply *reply;
//    if(!newRequest(request, QUrl(m_serverAddress + "/Tag/" + QString::number(tagID, 16).toUpper() + "/Location")))
//    {
//        /// Token has expired
//        return false;
//    }

//    reply = m_network->get(request);
//    connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
//    /// Set request type to make response parsing easier
//    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetTagLocation));
//    return true;
//}


BackendRESTConnection::RESTRequest *BackendRESTConnection::getContent(quint64 apID)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::GetContent;
    temp->parameters.append(QVariant(apID));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;
    if(newRequest(request, QUrl(m_serverAddress + "/AP/" + QString::number(apID, 16).toUpper() + "/Content")))
    {

//    RESTRequest *temp = new RESTRequest;
//    temp->parameters.append(QVariant(apID));
//    temp->operation = QNetworkAccessManager::GetOperation;
//    temp->requestType = BackendRESTConnection::GetContent;
//    temp->url = QUrl(m_serverAddress + "/AP/" + QString::number(apID, 16).toUpper() + "/Content");

//    if(!isRequestInList(temp, m_pendingRequests))
//    {
//        /// Request not in the list, add it
//        m_pendingRequests.append(temp);
//    }
//    else
//    {
//        /// Request already pending, return
//        delete temp;
//        return true;
//    }
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->get(request);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Set Request ID property type for response
        reply->setProperty("RequestID", QVariant(temp->requestID));
//        /// Set request type to make response parsing easier
//        reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetContent));
//    reply->setProperty("Parameters", QVariant(temp->parameters));
    }
    return temp;
}

BackendRESTConnection::RESTRequest *BackendRESTConnection::getContent(quint64 apID, quint16 minSerialNo)
{
    RESTRequest *temp = new RESTRequest;
    temp->requestType = BackendRESTConnection::GetContent;
    temp->parameters.append(QVariant(apID));
    temp->parameters.append(QVariant(minSerialNo));
    temp->timestamp = QDateTime::currentDateTime();
    temp->requestID = 0;
    temp->pending   = false;

    QNetworkRequest request;
    QNetworkReply *reply;
    if(newRequest(request, QUrl(m_serverAddress + "/AP/" + QString::number(apID, 16).toUpper() + "/Content?min=" + QString::number(minSerialNo))))
    {

//    RESTRequest *temp = new RESTRequest;
//    temp->parameters.append(QVariant(apID));
//    temp->parameters.append(QVariant(latestSerialNo));
//    temp->operation = QNetworkAccessManager::GetOperation;
//    temp->requestType = BackendRESTConnection::GetContent;
//    temp->url = QUrl(m_serverAddress + "/AP/" + QString::number(apID, 16).toUpper() + "/Contents");

//    if(!isRequestInList(temp, m_pendingRequests))
//    {
//        /// Request not in the list, add it
//        m_pendingRequests.append(temp);
//    }
//    else
//    {
//        /// Request already pending, return
//        delete temp;
//        return true;
//    }
        /// Set request ID (request ID 0 == failed, so we skip that)
        if(++m_requestID == 0) m_requestID++;
        temp->requestID   = m_requestID;
        temp->pending     = true;

        reply = m_network->get(request);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Set Request ID property type for response
        reply->setProperty("RequestID", QVariant(temp->requestID));
//        /// Set request type to make response parsing easier
//        reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetContent));
//    reply->setProperty("Parameters", QVariant(temp->parameters));
    }
    return temp;
}

///// @obsolete Rules are now just a type of content
//BackendRESTConnection::RESTRequest BackendRESTConnection::getRules(quint64 apID)
//{
//    QNetworkRequest request;
//    QNetworkReply *reply;
//    if(!newRequest(request, QUrl(m_serverAddress + "/AP/" + QString::number(apID,16).toUpper() + "/Rules")))
//    {
//        /// Token has expired
//        return false;
//    }

//    reply = m_network->get(request);
//    connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
//    /// Set request type to make response parsing easier
//    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetRules));
//    return true;
//}


//void BackendRESTConnection::startBackendTimer(int timeout)
//{
////    this->queryBackend();
//    m_backendTimer->start(timeout);
//}

void BackendRESTConnection::queryBackend()
{
////    /// @test Test GetContent
////    getContent(m_apID);
////    return;

//    /// Redo failed requests
////    foreach (RESTRequest *request, m_retryRequests)
//    for(int i = 0; i < m_failedRequests.length(); i++)
//    {
////        switch(m_failedRequests.at(i)->operation)
////        {
////            case QNetworkAccessManager::GetOperation:
////            this->getRequest(m_failedRequests.at(i)->url, m_failedRequests.at(i)->requestType);
////            delete m_failedRequests.takeAt(i);
////            break;

////            case QNetworkAccessManager::PutOperation:
////            this->putRequest(m_failedRequests.at(i)->url, m_failedRequests.at(i)->requestType, m_failedRequests.at(i)->data);
////            delete m_failedRequests.takeAt(i);
////            break;

////            case QNetworkAccessManager::PostOperation:
////            this->postRequest(m_failedRequests.at(i)->url, m_failedRequests.at(i)->requestType, m_failedRequests.at(i)->data);
////            delete m_failedRequests.takeAt(i);
////            break;

////            case QNetworkAccessManager::DeleteOperation:
////            this->deleteRequest(m_failedRequests.at(i)->url, m_failedRequests.at(i)->requestType);
//////            /// Delete Action requests are deleted only when they are succesful!
//////            /// @todo But what about other delete requests?
////            delete m_failedRequests.takeAt(i);
////            break;

////            default:
////            break;
////        }


//        switch(m_failedRequests.at(i)->requestType)
//        {
//            case BackendRESTConnection::GetAction:
//            {
//                RESTRequest *temp = m_failedRequests.takeAt(i);
//                getAction(temp->parameters.at(0).toString());
//                delete temp;
//            }
//            break;

//            case BackendRESTConnection::DeleteAPAction:
//            {
//                RESTRequest *temp = m_failedRequests.takeAt(i);
//                deleteAPAction(temp->parameters.at(0).toString());
//                delete temp;
//            }
//            break;

//            case BackendRESTConnection::PutNewTag:
//            {
//                RESTRequest *temp = m_failedRequests.takeAt(i);
//                putNewTag(temp->parameters.at(0).toULongLong());
//                delete temp;
//            }
//            break;

//            case BackendRESTConnection::PutTag:
//            {
//                RESTRequest *temp = m_failedRequests.takeAt(i);
//                putTag(temp->parameters.at(0).toULongLong(), temp->parameters.at(1).toUInt(), temp->parameters.at(2).toFloat());
//                delete temp;
//            }
//            break;

//            case BackendRESTConnection::GetContent:
//            {
//                RESTRequest *temp = m_failedRequests.takeAt(i);
//                getContent(temp->parameters.at(0).toULongLong());
//                delete temp;
//            }
//            break;

//            default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error: Unknown/unsupported request found in the m_failedRequests list. Deleting.";
//            delete m_failedRequests.takeAt(i);
//            break;
//        }
//    }

////    /// Retry deleting done Actions from the BE (Actions are removed from the m_doneActionsList in the deleteRequestFinished slot if successful)
////    /// @todo this list should be combined with the m_failedRequests list
////    if(!m_doneActionsList.isEmpty())
////    {
////        foreach(QString id, m_doneActionsList)
////        {
////            deleteAPAction(m_apID, id);
////        }
////        /// All done actions must be deleted from the backend until new ones can be downloaded!
////        return;
////    }

//    /// Request the default tag parameters
////    getDefaultTagParameters(m_apID);

//    /// Request new Actions
////    if(!m_aqRequestPending || ++m_backendTimeoutCounter > 5)
////    {
////        m_backendTimeoutCounter = 0;
//        getAPActionIDList(m_apID);
////    }
}
//void BackendRESTConnection::postEvent(Event::e_eventCategory category, quint16 errorCode, QString source, QString message, QString explanation)
//{
//    QByteArray tempCat;

//    switch(category)
//    {
//        case Event::error:
//        tempCat = "Error";
//        break;

//        case Event::warning:
//        tempCat = "Warning";
//        break;

//        case Event::info:
//        tempCat = "Info";
//        break;

//        default:
//        //Unknown category
//        //TODO: Should log this error in the future rather than just return
//        return;
//    }

//    QNetworkRequest request;

//    request.setUrl(QUrl(m_serverAddress + "/log"));
//    QNetworkReply *reply;

//    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

//    QByteArray temp = "{ \"Source\":\"" + source.toAscii() + "\" , \"Message\":\"" + message.toAscii()
//            + "\" , \"Category\":\"" + tempCat + "\" , \"ErrorCode\":" + QByteArray::number(errorCode)
//            + " , \"Explanation\":\"" + explanation.toAscii() + "\" }";

//    reply = m_network->post(request, temp);
//}

void BackendRESTConnection::requestError(QNetworkReply::NetworkError error)
{
    switch(error)
    {
        case QNetworkReply::NoError:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: NoError";
        break;

    case QNetworkReply::ConnectionRefusedError:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ConnectionRefusedError";
        break;
    case QNetworkReply::RemoteHostClosedError:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: RemoteHostClosedError";
        break;
    case QNetworkReply::HostNotFoundError:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: HostNotFoundError";
        break;
    case QNetworkReply::TimeoutError:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: TimeoutError";
        break;
    case QNetworkReply::OperationCanceledError:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: OperationCanceledError";
        break;
    case QNetworkReply::SslHandshakeFailedError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: SslHandshakeFailedError";
            break;
#if QT_VERSION >= 0x040700
    case QNetworkReply::TemporaryNetworkFailureError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: TemporaryNetworkFailureError";
            break;
#endif
    case QNetworkReply::UnknownNetworkError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: UnknownNetworkError";
            break;

    // proxy errors (101-199):
    case QNetworkReply::ProxyConnectionRefusedError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProxyConnectionRefusedError";
            break;
    case QNetworkReply::ProxyConnectionClosedError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProxyConnectionClosedError";
            break;
    case QNetworkReply::ProxyNotFoundError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProxyNotFoundError";
            break;
    case QNetworkReply::ProxyTimeoutError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProxyTimeoutError";
            break;
    case QNetworkReply::ProxyAuthenticationRequiredError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProxyAuthenticationRequiredError";
            break;
    case QNetworkReply::UnknownProxyError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: UnknownProxyError";
            break;

    // content errors (201-299):
    case QNetworkReply::ContentAccessDenied:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ContentAccessDenied";
            break;
    case QNetworkReply::ContentOperationNotPermittedError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ContentOperationNotPermittedError";
            break;
    case QNetworkReply::ContentNotFoundError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ContentNotFoundError";
            break;
    case QNetworkReply::AuthenticationRequiredError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: AuthenticationRequiredError";
            break;
    case QNetworkReply::ContentReSendError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ContentReSendError";
            break;
    case QNetworkReply::UnknownContentError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: UnknownContentError";
            break;

    // protocol errors
    case QNetworkReply::ProtocolUnknownError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProtocolUnknownError";
            break;
    case QNetworkReply::ProtocolInvalidOperationError:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProtocolInvalidOperationError";
            break;
            case QNetworkReply::ProtocolFailure:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProtocolFailure";
            break;

    }
}

void BackendRESTConnection::requestSslError(QList<QSslError> errorList)
{
    foreach(QSslError error, errorList)
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "SSL error:" << error.errorString();
    }
}

void BackendRESTConnection::downloadProgress (qint64 bytesReceived, qint64 bytesTotal)
{
//    m_backendTimer->start(20000);
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Download progress, received"
             << bytesReceived << "bytes out of" << bytesTotal;
}

//void BackendRESTConnection::resetAQRequestStatus()
//{
//    m_aqReply = NULL;
//    m_aqRequestPending = false;
//}


//bool BackendRESTConnection::getRequest(QUrl url, BackendRESTConnection::RESTRequestTypes requestType)
//{
//    QNetworkRequest request;
//    QNetworkReply *reply;
//    if(!newRequest(request, url))
//    {
//        /// Token has expired
//        return false;
//    }

//    reply = m_network->get(request);
//    connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
//    /// Set request type to make response parsing easier
//    reply->setProperty("RequestType", requestType);
//    return true;
//}

//bool BackendRESTConnection::postRequest(QUrl url, RESTRequestTypes requestType, const QByteArray &data)
//{
//    QNetworkRequest request;
//    QNetworkReply *reply;
//    if(!newRequest(request, url))
//    {
//        /// Token has expired
//        return false;
//    }

//    reply = m_network->post(request, data);
//    connect(reply,SIGNAL(finished()),this,SLOT(postRequestFinished()));
//    /// Set request type to make response parsing easier
//    reply->setProperty("RequestType", requestType);
//    return true;
//}

//bool BackendRESTConnection::putRequest(QUrl url, RESTRequestTypes requestType, const QByteArray &data)
//{
//    QNetworkRequest request;
//    QNetworkReply *reply;
//    if(!newRequest(request, url))
//    {
//        /// Token has expired
//        return false;
//    }

//    reply = m_network->put(request, data);
//    connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
//    /// Set request type to make response parsing easier
//    reply->setProperty("RequestType", requestType);
//    return true;
//}

//bool BackendRESTConnection::deleteRequest(QUrl url, BackendRESTConnection::RESTRequestTypes requestType)
//{
//    QNetworkRequest request;
//    QNetworkReply *reply;
//    if(!newRequest(request, url))
//    {
//        /// Token has expired
//        return false;
//    }

//    reply = m_network->deleteResource(request);
//    connect(reply,SIGNAL(finished()),this,SLOT(deleteRequestFinished()));
//    /// Set request type to make response parsing easier
//    reply->setProperty("RequestType", requestType);
//    return true;
//}


//bool BackendRESTConnection::isRequestInList(RESTRequest *request, //QNetworkAccessManager::Operation operation, QUrl url, BackendRESTConnection::RESTRequestTypes requestType, const QByteArray &data,
//                                            const QList<RESTRequest*> &requestList)
//{
//    foreach (RESTRequest *r, requestList)
//    {
//        if(r->operation   == request->operation   &&
//           r->parameters  == request->parameters  &&
//           r->requestType == request->requestType &&
//           r->url         == request->url)
//        {
//            return true;
//        }
//    }
//    return false;
//}

bool BackendRESTConnection::unCompressResponse(QByteArray &data)
{
//    QByteArray temp = data;
    qDebug() << data;
    /// Remove XML header&footer
    data = data.replace("<base64Binary xmlns=\"http://schemas.microsoft.com/2003/10/Serialization/\">", "");
    data = data.replace("</base64Binary>", "");
//        temp = temp.mid(74, 217 - 74 + 1);
    qDebug() << data;
    /// Base64 decoding
    data = QByteArray::fromBase64(data);

    qDebug() << data;

//    qDebug() << "Size header:" << qFromBigEndian<quint32>((uchar*)data.left(4).data());

//    QByteArray temp;

//    temp = qUncompress(data);

    /// zlib decompression
    data = qUncompress(data);


//    qDebug() << "data length:" << data.length();
//    qDebug() << "temp length:" << temp.length();



    qDebug() << data;
//    qDebug() << qCompress(data);
    return true;
//    return data;
}
