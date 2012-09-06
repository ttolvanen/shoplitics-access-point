#include "backendrestconnection.h"


BackendRESTConnection::BackendRESTConnection(QString serverAddress, int serverPort, QString serverPath, /*quint64 apID,*/ QObject *parent) :
    QObject(parent)
{
    m_requestID = 1;
//    m_apID = apID;
//    m_aqReply = NULL;
//    m_backendTimeoutCounter = 0;
    m_useOAuth = true;
    m_tokenRequestPending = false;
//    m_aqRequestPending = false;

//    m_retryRequests = new QList<RESTRequest>();
//    this->moveToThread(backendThread);
    m_network = new QNetworkAccessManager(this);

//    m_network->moveToThread(backendThread);
//    m_network->setParent(this);
    m_serverAddress = serverAddress;
    m_serverPath = serverPath;
    m_serverPort = serverPort;
//    QObject::connect(m_network, SIGNAL(finished(QNetworkReply *)), SLOT(requestFinished(QNetworkReply *)));
    QObject::connect(m_network, SIGNAL(authenticationRequired(QNetworkReply *, QAuthenticator *)), this,
                     SLOT(authenticationRequiredError(QNetworkReply *, QAuthenticator *)));

    m_pendingRequests = 0;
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
    if(!force)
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
    values.addQueryItem("scope", m_serverAddress + m_serverPath /// Don't use the port number here
                        /* + "AP"*/
                        /*"http://localhost:81/APRestService.svc/AP"*/);

    data = values.encodedQuery();
    m_tokenRequestPending = true;
    QNetworkReply *reply = m_network->post(request,data);
    connect(reply,SIGNAL(finished()),this,SLOT(receivedToken()));

    /// Used for embedded SSL error workaround
    connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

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



    if(status >= 200 && status <= 226)  /// Success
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
    /// Decrement m_pendingRequests variable
    if(m_pendingRequests > 0) m_pendingRequests--;

    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Get request response received";
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    QJson::Parser jsonParser;
    QVariant responseData;
    QByteArray temp = reply->readAll();
//    qDebug() << temp;
    /// Check if the request was successfully

    if(isReplyOK(reply, QNetworkAccessManager::GetOperation))
    {
        /// Check if there is a RequestID dynamic property set. If not then the user doesn't want a response (This should obviously be set for all get-requests, but we check it anyway)
        if(reply->dynamicPropertyNames().contains("RequestID"))
        {
            bool ok;
    //        temp = reply->readAll();
            /// @note unCompressResponse only returns true at the moment
//            if(!unCompressResponse(temp)) return;
            /// Parse response data into a QVariant object
            responseData = jsonParser.parse(temp, &ok);

            if(ok)
            {
                emit response(true, reply->property("RequestID").toUInt(), responseData);
            }
            else
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "An error occurred during parsing a response from the backend on line "
                                                                                    << QString::number(jsonParser.errorLine()) << jsonParser.errorString();
            }
        }
    }
    else
    {
        /// Error occurred
        qDebug() << temp;
        /// Don't emit a response signal if there is no RequestID for the request
        if(reply->dynamicPropertyNames().contains("RequestID"))
        {
            emit response(false, reply->property("RequestID").toUInt(), responseData);
        }
    }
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
    /// Decrement m_pendingRequests variable
    if(m_pendingRequests > 0) m_pendingRequests--;

    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();


    /// Check if the request was successful
    bool replyOK = isReplyOK(reply, QNetworkAccessManager::PutOperation);

//    /// @test bug hunting
//    if(reply->dynamicPropertyNames().contains("RequestType"))
//    {
//        qDebug() << "RequestType" << reply->property("RequestType").toUInt();
//    }


    /// Check if there is a RequestID dynamic property set. If not then the user doesn't want a response
    if(reply->dynamicPropertyNames().contains("RequestID"))
    {
        emit response(replyOK, reply->property("RequestID").toUInt());
    }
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
    /// Decrement m_pendingRequests variable
    if(m_pendingRequests > 0) m_pendingRequests--;

    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    qDebug() << isReplyOK(reply, QNetworkAccessManager::PostOperation);

    qDebug() << reply->readAll();

//    QList<QByteArray> headers = reply->rawHeaderList();

//    foreach(QByteArray header, headers)
//    {
//        qDebug() << header << reply->rawHeader(header);
//    }

    /// Check if there is a RequestID dynamic property set. If not then the user doesn't want a response
    if(reply->dynamicPropertyNames().contains("RequestID"))
    {
        /// Check if the request was successful
        bool replyOK = isReplyOK(reply, QNetworkAccessManager::PostOperation);

        emit response(replyOK, reply->property("RequestID").toUInt());
    }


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
    /// Decrement m_pendingRequests variable
    if(m_pendingRequests > 0) m_pendingRequests--;

    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();


    /// Check if the request was successful
    bool replyOK = isReplyOK(reply, QNetworkAccessManager::DeleteOperation);

    /// Check if there is a RequestID dynamic property set. If not then the user doesn't want a response
    if(reply->dynamicPropertyNames().contains("RequestID"))
    {

        qDebug() << replyOK;
        emit response(replyOK, reply->property("RequestID").toUInt());
    }
}


void BackendRESTConnection::authenticationRequiredError(QNetworkReply */*reply*/, QAuthenticator */*authenticator*/)
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Authentication required to the backend server.";
    /// @todo requestToken() ?
}

inline bool BackendRESTConnection::newRequest(QNetworkRequest &request, QUrl url, bool bypassRequestCountCheck)
{
    if(m_useOAuth)
    {
        if(m_tokenTimeStamp.time() < m_tokenTimeStamp.currentDateTime().time())
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Token expired, requesting a new one";
            requestToken();
            return false;
        }
        request.setRawHeader("Authorization",m_token.toAscii());
    }

    /// Check if there are already enough requests running
    /// @todo Can we increment the variable here or only after the actual request has been made?
    if(!bypassRequestCountCheck)
    {
        if(m_pendingRequests >= MAX_PENDING_REQUESTS) return false;
        else m_pendingRequests++;
    }
    else m_pendingRequests++;

    request.setUrl(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "New backend request. URL:" << url.toString();
    return true;
}

bool BackendRESTConnection::putAP(quint64 apID, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::PutAP;
        request->parameters.append(QVariant(apID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP")))
    {

        QByteArray json = ("{ \"AP\" : " + QString::number(apID, 16).toUpper() + "}").toAscii();

        reply = m_network->put(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));

        /// Set Request ID property type for response parsing
        if(request != 0)
        {
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::putAPSettings(quint64 apID, const QByteArray &settings, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::PutAPSettings;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(settings));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + QString::number(apID, 16).toUpper() + "/Settings")))
    {
        reply = m_network->put(netreq, settings);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));

        /// Set Request ID property type for response parsing
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::getAPSettings(quint64 apID, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::GetAPSettings;
        request->parameters.append(QVariant(apID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + QString::number(apID, 16).toUpper() + "/Settings")))
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));

        /// Set Request ID property type for response parsing
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::getAPActionIDList(quint64 apID, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::GetAPActionIDList;
        request->parameters.append(QVariant(apID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + QString::number(apID, 16).toUpper() + "/ActionQueue")))
    {

        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));

        /// Set Request ID property type for response parsing
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::getAction(quint64 apID, const QString &actionID, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::GetAction;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(actionID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + QString::number(apID, 16).toUpper() + "/ActionQueue/" + actionID)), true)
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));

        /// Set Request ID property type for response parsing
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::getActions(quint64 apID, const QString &minActionID, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::GetActions;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(minActionID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + QString::number(apID, 16).toUpper() + "/ActionQueue?min=" + minActionID)), true)
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));

        /// Set Request ID property type for response parsing
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::getActions(quint64 apID, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::GetActions;
        request->parameters.append(QVariant(apID));
//        request->parameters.append(QVariant(minActionID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + QString::number(apID, 16).toUpper() + "/ActionQueue")), true)
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));

        /// Set Request ID property type for response parsing
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}


bool BackendRESTConnection::deleteAction(quint64 apID, const QString &actionID, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::DeleteAPAction;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(actionID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }


    QNetworkRequest netreq;
    QNetworkReply *reply;

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + QString::number(apID, 16).toUpper() + "/ActionQueue/" + actionID)))
    {
        reply = m_network->deleteResource(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(deleteRequestFinished()));

        /// Set Request ID property type for response
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::getDefaultTagParameters(quint64 apID, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::GetDefaultTagParameters;
        request->parameters.append(QVariant(apID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + QString::number(apID, 16).toUpper() + "/DefaultTagParameters")))
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));

        /// Set Request ID property type for response
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::postAPAlert(quint64 apID/* alert */, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::PostAPAlert;
        request->parameters.append(QVariant(apID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    QByteArray json = "{ \"Alert\" : \"0\"}";
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + QString::number(apID, 16).toUpper() + "/Alert")))
    {
        reply = m_network->post(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(postRequestFinished()));

        /// Set Request ID property type for response
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::getAPMeta(quint64 apID, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::GetAPMeta;
        request->parameters.append(QVariant(apID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(!newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + QString::number(apID, 16).toUpper() + "/Meta")))
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));

        /// Set Request ID property type for response
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::putNewTag(const QString &tagID, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::PutNewTag;
        request->parameters.append(QVariant(tagID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;

    QByteArray json = ("{ \"ID\" : " + tagID.toUpper() + "}").toAscii();

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/Tag")))
    {
        reply = m_network->put(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));

        /// Set Request ID property type for response
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::putTag(const QString &tagID, qint8 rssi, float voltage, RESTRequest *request)
{
    if(request != 0)
    {
//        request  = new RESTRequest;
        request->requestType = BackendRESTConnection::PutTag;
        request->parameters.append(QVariant(tagID));
        request->parameters.append(QVariant(rssi));
        request->parameters.append(QVariant(voltage));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;

    QByteArray json = ("{ \"Voltage\" : " + QString::number(voltage) +
                       ", \"RSSI\" : " + QString::number(rssi) + "}").toAscii();


    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/Tag/" + tagID.toUpper())))
    {
        reply = m_network->put(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));

        /// Set Request ID property type for response
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
//            /// @test bug hunting
//            reply->setProperty("RequestType", QVariant(request->requestType));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::putTagVoltage(const QString &tagID, float voltage, RESTRequest *request)
{
    if(request != 0)
    {
//        request  = new RESTRequest;
        request->requestType = BackendRESTConnection::PutTagVoltage;
        request->parameters.append(QVariant(tagID));
        request->parameters.append(QVariant(voltage));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;

    QByteArray json = ("{ \"Voltage\" : " + QString::number(voltage) + "}").toAscii();

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/Tag/" + tagID + "/Voltage")))
    {
        reply = m_network->put(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));

        /// Set Request ID property type for response
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::putTagRSSIValue(const QString &tagID, qint8 rssi, RESTRequest *request)
{
    if(request != 0)
    {
//         request  = new RESTRequest;
         request->requestType = BackendRESTConnection::PutTagRSSIValue;
         request->parameters.append(QVariant(tagID));
         request->parameters.append(QVariant(rssi));
//        request->timestamp = QDateTime::currentDateTime();
         request->requestID = m_requestID++;
         request->pending   = false;
    }
    QNetworkRequest netreq;
    QNetworkReply *reply;

    QByteArray json = ( /*"{ \"Voltage\" : " + QString::number(voltage) +*/
                    /*",*/ "{ \"RSSI\" : " + QString::number(rssi) + "}").toAscii();

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/Tag/" + tagID)))
    {
        reply = m_network->put(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));

        /// Set Request ID property type for response
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::getAPTags(const QString &apID, RESTRequest *request)
{
    if(request != 0)
    {
        request->requestType = BackendRESTConnection::GetAPTags;
        request->parameters.append(QVariant(apID));
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/Tag/?AP=" + apID)))
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));

        /// Set Request ID property type for response
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::getContent(quint64 apID, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::GetContent;
        request->parameters.append(QVariant(apID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + QString::number(apID, 16).toUpper() + "/Content")))
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));

        /// Set Request ID property type for response
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::getContent(quint64 apID, quint16 minSerialNo, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::GetContent;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(minSerialNo));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + QString::number(apID, 16).toUpper() + "/Content?min=" + QString::number(minSerialNo))))
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));

        /// Set Request ID property type for response
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}


bool BackendRESTConnection::postAPEvent(const QString &apID, Client::EventType eventType, const QString &message, const QString &details, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::PostAPEvent;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(eventType));
        request->parameters.append(QVariant(message));
        request->parameters.append(QVariant(details));
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;

    QByteArray json = ( "{ \"EventType\" : " + QString::number((int)eventType) +
                       ", \"Message\" : \"" + message).toAscii();

    if(details.isEmpty()) json.append("\"}");
    else json.append(("\", \"DetailedMessage\" : \"" + details + "\"}").toAscii());

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID.toUpper() + "/Log")))
    {
        reply = m_network->post(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(postRequestFinished()));

        /// Set Request ID property type for response
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRESTConnection::postTagEvent(const QString &tagID, Client::EventType eventType, const QString &message, const QString &details, RESTRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRESTConnection::PostTagEvent;
        request->parameters.append(QVariant(tagID));
        request->parameters.append(QVariant(eventType));
        request->parameters.append(QVariant(message));
        request->parameters.append(QVariant(details));
        request->requestID = m_requestID++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;

    QByteArray json = ( "{ \"EventType\" : " + QString::number((int)eventType) +
                       ", \"Message\" : \"" + message).toAscii();

    if(details.isEmpty()) json.append("\"}");
    else json.append(("\", \"DetailedMessage\" : \"" + details + "\"}").toAscii());

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/Tag/" + tagID.toUpper() + "/Log")))
    {
        reply = m_network->post(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(postRequestFinished()));

        /// Set Request ID property type for response
        if(request != 0)
        {
            //QObject::connect(&request->timer, SIGNAL(timeout()), request, SLOT(timeout()));
//            QObject::connect(reply, SIGNAL(finished()), &request->timer,SLOT(stop()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}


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

//void BackendRESTConnection::downloadProgress (qint64 bytesReceived, qint64 bytesTotal)
//{
////    m_backendTimer->start(20000);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Download progress, received"
//             << bytesReceived << "bytes out of" << bytesTotal;
//}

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

void BackendRESTConnection::sslErrorHandler(/*QNetworkReply *qnr, */const QList<QSslError> &/*errlist*/)
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->ignoreSslErrors();
}


