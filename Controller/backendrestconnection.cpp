#include "backendrestconnection.h"

BackendRESTConnection::BackendRESTConnection(QString server, /*QThread *backendThread,*/ QObject *parent) :
    QObject(parent)
{
    m_tokenRequestPending = false;
//    this->moveToThread(backendThread);
    m_network = new QNetworkAccessManager(this);
//    m_network->moveToThread(backendThread);
//    m_network->setParent(this);
    m_serverAddress = server;
//    QObject::connect(m_network, SIGNAL(finished(QNetworkReply *)), SLOT(requestFinished(QNetworkReply *)));
    QObject::connect(m_network, SIGNAL(authenticationRequired(QNetworkReply *, QAuthenticator *)),
                     SLOT(authenticationRequiredError(QNetworkReply *, QAuthenticator *)));
    /// Request an OAuth token
//    requestToken();
}

void BackendRESTConnection::requestToken()
{
    /// Check if there is already a pending token request
    if(m_tokenRequestPending) return;

    if(m_tokenTimeStamp.time() > m_tokenTimeStamp.currentDateTime().time())
    {
        qDebug() << "Token has not expired yet";
        qDebug() << "Time Left: " <<
                    (m_tokenTimeStamp.toTime_t() - m_tokenTimeStamp.currentDateTime().toTime_t()) << "seconds";
        return;
    }

//    QNetworkRequest request(QUrl("https://tagcloud.accesscontrol.windows.net/WRAPv0.9/"));
    QNetworkRequest request(QUrl("https://tagcloud.accesscontrol.windows.net/v2/OAuth2-13"));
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
    values.addQueryItem("scope", m_serverAddress + "AP"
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

    /// Check for http errors
    if(reply->error() != QNetworkReply::NoError) {
        qDebug() << "Error while requesting new OAuth token:" << reply->errorString() << "HTTP Status Code: " <<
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

    reply->deleteLater();
}

bool BackendRESTConnection::isReplyOK(QNetworkReply *reply, QNetworkAccessManager::Operation operation)
{
    /// Check the request type
    if(reply->operation() != operation)
    {
        qDebug() << "Error. Wrong request type.";
        return false;
    }

    int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

    /// Check error
    if(reply->error() > 0)
    {
        /// Don't print ActionQueue not found errors
        if((RESTRequestTypes)reply->property("RequestType").toInt() != GetAPActionQueue)
        {
            qDebug() << "Error" << reply->errorString() << ", HTTP status code" << status;
        }
        return false;
    }

    /// Check if the reply contains the "RequestType" dynamic property name set in the request method
    /// @note replies should always contain this, this might be unnecessary
    if(!reply->dynamicPropertyNames().contains("RequestType"))
    {
        qDebug() << "Error. RequestType property name not found in reply object!";
        return false;
    }

    /// Check if there was something wrong with the authentication (OAuth token expired)
    if(status == 401)
    {
        requestToken();
        return false;
    }

    if(status >= 200 && status <= 226)  //Success
    {
        return true;
    }
    else
    {
        qDebug() << "Error. Request failed. HTTP Status code:" << status;
        return false;
    }
}

void BackendRESTConnection::getRequestFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());

    /// Check if the request was successful
    if(!isReplyOK(reply, QNetworkAccessManager::GetOperation))
    {
        return;
    }

    QJson::Parser jsonParser;
    bool ok;

    /// Parse response data into a QVariant object
    QVariant response = jsonParser.parse(reply->readAll(), &ok);
    if(!ok)
    {
//                    emit logEvent(Event::error, 12, "Master", "An error occurred during parsing a response from the backend on line "
//                                  + QString::number(jsonParser.errorLine()), jsonParser.errorString());
        return;
    }

    /// Check what was the request that we made
    switch((RESTRequestTypes)reply->property("RequestType").toInt())
    {
        case GetAPSettings:
        qDebug() << "GetAPSettings response parsing not implemented yet";
        break;

        case GetAPActionQueue:
        {
//            emit newActionListJSON(response);

            QVariantList apActions    = response.toMap()["APAction"].toList();
            QVariantList isfbWriteActions  = response.toMap()["ISFBWriteAction"].toList();
            QVariantList imageChangeActions = response.toMap()["ImageChangeAction"].toList();
            QList<Action*> actionList;

            if(isfbWriteActions.size() > 0)
            {
                foreach(QVariant action, isfbWriteActions)
                {
                    actionList.append(new ISFBWriteAction(action.toMap()));
                }
            }

            if(imageChangeActions.size() > 0)
            {
                foreach(QVariant action, imageChangeActions)
                {
                    actionList.append(new ImageChangeAction(action.toMap()));
                }
            }

            emit newActionList(actionList);
        }
        break;

        case GetDefaultTagParameters:
        qDebug() << "GetDefaultTagParameters response parsing not implemented yet";
        break;

        case GetAPMeta:
        qDebug() << "GetAPMeta response parsing not implemented yet";
        break;

        case GetTagLocation:
        qDebug() << "GetTagLocation response parsing not implemented yet";
        break;

        default:
        qDebug() << "Error. Unknown response received from REST";
        break;
    }


    reply->deleteLater();
}

void BackendRESTConnection::putRequestFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());

    /// Check if the request was successful
    if(!isReplyOK(reply, QNetworkAccessManager::PutOperation))
    {
        return;
    }


    /// Check what was the request that we made
    switch((RESTRequestTypes)reply->property("RequestType").toInt())
    {
        case PutTagRSSIValue:
//                    qDebug() << "RSSI value PUT successful";
        break;

        case PutTagVoltage:
//                    qDebug() << "Voltage value PUT successful";
        break;

        case PutTag:
//        qDebug() << "Tag status data PUT successful";
        break;

        default:
        qDebug() << "Error. Unknown response received from REST";
        break;
    }

    reply->deleteLater();
}

void BackendRESTConnection::postRequestFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());

    /// Check if the request was successful
    if(!isReplyOK(reply, QNetworkAccessManager::PostOperation))
    {
        return;
    }


    /// Check what was the request that we made
    switch((RESTRequestTypes)reply->property("RequestType").toInt())
    {
        case PostAPAlert:
        break;

        case PutNewTag:
        qDebug() << "New tag succesfully posted to backend";
        break;

        default:
        qDebug() << "Error. Unknown response received from REST";
        break;
    }

    reply->deleteLater();
}

void BackendRESTConnection::deleteRequestFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());

    /// Check if the request was successful
    if(!isReplyOK(reply, QNetworkAccessManager::DeleteOperation))
    {
        return;
    }


    /// Check what was the request that we made
    switch((RESTRequestTypes)reply->property("RequestType").toInt())
    {
        case DeleteAPAction:
        emit actionDeletedFromBackend(reply->property("ActionID").toString());
        break;

        case DeleteAPActionQueue:
        /// @deprecated Actions are deleted one by one
        break;

        default:
        qDebug() << "Error. Unknown RequestType property found in reply object!";
        break;
    }

    reply->deleteLater();
}

/// @deprecated There is now separate slots for the different REST operations (get, put, post, delete)
void BackendRESTConnection::requestFinished(/*QNetworkReply *reply*/)
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());

    QJson::Parser jsonParser;
    bool ok;

//    QNetworkRequest request = reply->request();

//    QString url = reply->request().url().toString();
    int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();


    /// Check error
    if(reply->error() > 0)
    {
        /// Don't print ActionQueue not found errors
        if((RESTRequestTypes)reply->property("RequestType").toInt() != GetAPActionQueue)
        {
            qDebug() << "Error" << reply->errorString() << ", HTTP status code" << status;
        }
        return;
    }


    /// Check if the reply contains the "RequestType" dynamic property name set in the request method
    /// @note reply should always contain this, this might be unnecessary
    if(!reply->dynamicPropertyNames().contains("RequestType"))
    {
        qDebug() << "Error. RequestType property name not found in reply object!";
        return;
    }

    switch(reply->operation())
    {
        case QNetworkAccessManager::GetOperation:
            if(status >= 200 && status <= 226)  //Success
            {
                /// Parse response data into a QVariant object
                QVariant response = jsonParser.parse(reply->readAll(), &ok);
                if(!ok)
                {
//                    emit logEvent(Event::error, 12, "Master", "An error occurred during parsing a response from the backend on line "
//                                  + QString::number(jsonParser.errorLine()), jsonParser.errorString());
                    return;
                }

                /// Check what was the request that we made
                switch((RESTRequestTypes)reply->property("RequestType").toInt())
                {
                    case GetAPSettings:
                    break;

                    case GetAPActionQueue:
                    {
//                        emit newActionListJSON(response);

//                        QVariantList apActions    = response.toMap()["APAction"].toList();
//                        QVariantList isfbWriteActions  = response.toMap()["ISFBWriteAction"].toList();
//                        QVariantList imageChangeActions = response.toMap()["ImageChangeAction"].toList();
//                        QList<Action*> actionList;

//                        if(isfbWriteActions.size() > 0)
//                        {
//                            foreach(QVariant action, isfbWriteActions)
//                            {
//                                actionList.append(new ISFBWriteAction(action.toMap()));
//                            }
//                        }

//                        if(imageChangeActions.size() > 0)
//                        {
//                            foreach(QVariant action, imageChangeActions)
//                            {
//                                actionList.append(new ImageChangeAction(action.toMap()));
//                            }
//                        }

//                        emit newActionList(actionList);
                    }
                    break;

                    case GetDefaultTagParameters:
                    break;

                    case GetAPMeta:
                    break;

                    case GetTagLocation:
                    break;

                    default:
                    qDebug() << "Error. Unknown response received from REST. HTTP Status code:" << status;
                    break;
                }
            }
            else
            {
                qDebug() << "Error. GET operation failed. HTTP Status code:" << status;
            }
        break;

        case QNetworkAccessManager::PutOperation:
            if(status >= 200 && status <= 226)  //Success
            {
                /// Check what was the request that we made
                switch((RESTRequestTypes)reply->property("RequestType").toInt())
                {
                    case PutTagRSSIValue:
//                    qDebug() << "RSSI value PUT successful";
                    break;

                    case PutTagVoltage:
//                    qDebug() << "Voltage value PUT successful";
                    break;

                    default:
                    qDebug() << "Error. Unknown response received from REST. HTTP Status code:" << status;
                    break;

                }
            }
            else
            {
                qDebug() << "Error. PUT operation failed. HTTP Status code:" << status;
            }
        break;

        case QNetworkAccessManager::PostOperation:
//            if(status >= 200 && status <= 226)  //Success
//            {
//                if(url.contains(QRegExp("/REST/log$")))  //An event was successfully logged to backend
//                {
//                    //TODO: do we need to do anything?
//                }
//                else
//                {
//                    //Unknown url
//                }
//            }
//            else
//            {
//                //TODO: put operation failed, how can it be reported to whoever sent it?
//            }
        break;

        case QNetworkAccessManager::DeleteOperation:
            if(status >= 200 && status <= 226)  //Success
            {
                switch((RESTRequestTypes)reply->property("RequestType").toInt())
                {
                    case DeleteAPAction:
                    emit actionDeletedFromBackend(reply->property("ActionID").toString());
                    break;

                    case DeleteAPActionQueue:
                    /// @deprecated Actions are deleted one by one(?)
                    break;

                    default:
                    qDebug() << "Error. Unknown RequestType property found in reply object!";
                    break;
                }
            }
        break;

        default:
        break;
    }
    reply->deleteLater();
}

void BackendRESTConnection::authenticationRequiredError(QNetworkReply */*reply*/, QAuthenticator */*authenticator*/)
{
    qDebug() << "Error. Authentication required to the backend server.";
    /// @todo requestToken() ?
}

inline bool BackendRESTConnection::newRequest(QNetworkRequest &request, QUrl url)
{
    if(m_tokenTimeStamp.time() < m_tokenTimeStamp.currentDateTime().time())
    {
        qDebug() << "Token expired, requesting a new one";
        requestToken();
        return false;
    }
    request.setRawHeader("Authorization",m_token.toAscii());
    request.setUrl(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    return true;
}

bool BackendRESTConnection::putAP(quint64 apID)
{
    QNetworkRequest request;
    QNetworkReply *reply;
    if(!newRequest(request, QUrl(m_serverAddress + "AP")))
    {
        /// Token has expired
        return false;
    }

//    request.setUrl(QUrl(m_serverAddress + "AP"));
//    QNetworkReply *reply;

//    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QByteArray json = ("{ \"AP\" : " + QString::number(apID) + "}").toAscii();

    reply = m_network->put(request, json);
    connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutAPSettings));
    return true;
}

bool BackendRESTConnection::putAPSettings(quint64 apID, const QByteArray &settings)
{
    QNetworkRequest request;
    QNetworkReply *reply;
    if(!newRequest(request, QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/Settings")))
    {
        /// Token has expired
        return false;
    }

    reply = m_network->put(request, settings);
    connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutAPSettings));
    return true;
}

bool BackendRESTConnection::getAPSettings(quint64 apID)
{
    QNetworkRequest request;
    QNetworkReply *reply;
    if(!newRequest(request, QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/Settings")))
    {
        /// Token has expired
        return false;
    }

    reply = m_network->get(request);
    connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetAPSettings));
    return true;
}

bool BackendRESTConnection::getAPActionQueue(quint64 apID)
{
    QNetworkRequest request;
    QNetworkReply *reply;
    if(!newRequest(request, QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/ActionQueue")))
    {
        /// Token has expired
        return false;
    }

    reply = m_network->get(request);
    connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetAPActionQueue));
    return true;
}

bool BackendRESTConnection::deleteAPAction(quint64 apID, QString actionID)
{
    QNetworkRequest request;
    QNetworkReply *reply;
    if(!newRequest(request, QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/ActionQueue/" + actionID)))
    {
        /// Token has expired
        return false;
    }

    reply = m_network->deleteResource(request);
    connect(reply,SIGNAL(finished()),this,SLOT(deleteRequestFinished()));
    /// Set request type, AP ID & Action ID to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::DeleteAPAction));
//    reply->setProperty("APID", QVariant(apID));
    reply->setProperty("ActionID", QVariant(actionID));
    return true;
}

// /// @deprecated Actions are deleted one by one
//bool BackendRESTConnection::deleteAPActionQueue(quint64 apID)
//{
//    QNetworkRequest request;
//    QNetworkReply *reply;
//    if(!newRequest(request, QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/ActionQueue")))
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

bool BackendRESTConnection::getDefaultTagParameters(quint64 apID)
{
    QNetworkRequest request;
    QNetworkReply *reply;
    if(!newRequest(request, QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/DefaultTagParameters")))
    {
        /// Token has expired
        return false;
    }

    reply = m_network->get(request);
    connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetDefaultTagParameters));
    return true;
}

bool BackendRESTConnection::postAPAlert(quint64 apID/* alert */)
{
    QNetworkRequest request;
    QNetworkReply *reply;
    if(!newRequest(request, QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/Alert")))
    {
        /// Token has expired
        return false;
    }

    QByteArray json = "{ \"Alert\" : \"0\"}";

    reply = m_network->post(request, json);
    connect(reply,SIGNAL(finished()),this,SLOT(postRequestFinished()));
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PostAPAlert));
    return true;
}

bool BackendRESTConnection::getAPMeta(quint64 apID)
{
    QNetworkRequest request;
    QNetworkReply *reply;
    if(!newRequest(request, QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/Meta")))
    {
        /// Token has expired
        return false;
    }

    reply = m_network->get(request);
    connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetAPMeta));
    return true;
}

bool BackendRESTConnection::putNewTag(quint64 tagID)
{
    QNetworkRequest request;
    QNetworkReply *reply;
    if(!newRequest(request, QUrl(m_serverAddress + "Tag")))
    {
        /// Token has expired
        return false;
    }

    QByteArray json = ("{ \"ID\" : " + QString::number(tagID) + "}").toAscii();

    reply = m_network->put(request, json);
    connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutNewTag));
    return true;
}

bool BackendRESTConnection::putTag(quint64 tagID, quint8 rssi, float voltage)
{
    QNetworkRequest request;
    QNetworkReply *reply;
    if(!newRequest(request, QUrl(m_serverAddress + "Tag/" + QString::number(tagID))))
    {
        /// Token has expired
        return false;
    }

    QByteArray json = ("{ \"Voltage\" : " + QString::number(voltage) +
                       ", \"Rssi\" : " + QString::number(rssi) + "}").toAscii();

    reply = m_network->put(request, json);
    connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutTag));
    return true;
}

bool BackendRESTConnection::putTagVoltage(quint64 tagID, float voltage)
{
    QNetworkRequest request;
    QNetworkReply *reply;
    if(!newRequest(request, QUrl(m_serverAddress + "Tag/" + QString::number(tagID) + "/Voltage")))
    {
        /// Token has expired
        return false;
    }

    QByteArray json = ("{ \"Voltage\" : " + QString::number(voltage) + "}").toAscii();

    reply = m_network->put(request, json);
    connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutTagVoltage));
    return true;
}

bool BackendRESTConnection::putTagRSSIValue(quint64 tagID, quint8 rssi)
{
    QNetworkRequest request;
    QNetworkReply *reply;
    if(!newRequest(request, QUrl(m_serverAddress + "Tag/" + QString::number(tagID) + "/RSSI")))
    {
        /// Token has expired
        return false;
    }

    QByteArray json = ("{ \"Rssi\" : " + QString::number(rssi) + "}").toAscii();

    reply = m_network->put(request, json);
    connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutTagRSSIValue));
    return true;
}

bool BackendRESTConnection::getTagLocation(quint64 tagID)
{
    QNetworkRequest request;
    QNetworkReply *reply;
    if(!newRequest(request, QUrl(m_serverAddress + "Tag/" + QString::number(tagID) + "/Location")))
    {
        /// Token has expired
        return false;
    }

    reply = m_network->get(request);
    connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetTagLocation));
    return true;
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

//    request.setUrl(QUrl(m_serverAddress + "log"));
//    QNetworkReply *reply;

//    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

//    QByteArray temp = "{ \"Source\":\"" + source.toAscii() + "\" , \"Message\":\"" + message.toAscii()
//            + "\" , \"Category\":\"" + tempCat + "\" , \"ErrorCode\":" + QByteArray::number(errorCode)
//            + " , \"Explanation\":\"" + explanation.toAscii() + "\" }";

//    reply = m_network->post(request, temp);
//}
