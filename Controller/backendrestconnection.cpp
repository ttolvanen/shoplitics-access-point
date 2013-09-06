#include "backendrestconnection.h"


BackendRestConnection::BackendRestConnection(int serverID, QString serverAddress, int serverPort, QString serverPath,
                                             QUrl authServerUrl, QString authClientID, QString authClientSecret, QObject *parent) :
    QObject(parent)
{
    m_serverID = serverID;
    m_requestIDCounter = 1;
    m_useOAuth = true;
    m_tokenRequestPending = false;
    m_network = new QNetworkAccessManager(this);

    m_serverAddress = serverAddress;
    m_serverPath = serverPath;
    m_serverPort = serverPort;
//    QObject::connect(m_network, SIGNAL(finished(QNetworkReply *)), SLOT(requestFinished(QNetworkReply *)));
    QObject::connect(m_network, SIGNAL(authenticationRequired(QNetworkReply *, QAuthenticator *)), this,
                     SLOT(authenticationRequiredError(QNetworkReply *, QAuthenticator *)));

    m_runningRequests = 0;
    m_maxRunningRequests = 5;

    m_authServerUrl     = authServerUrl;
    m_authClientID      = authClientID;
    m_authClientSecret  = authClientSecret;
}

BackendRestConnection::BackendRestConnection(int serverID, QString serverAddress, int serverPort, QString serverPath, QObject *parent) :
    QObject(parent)
{
    m_serverID = serverID;
    m_requestIDCounter = 1;
    m_useOAuth = false;
    m_tokenRequestPending = false;
    m_network = new QNetworkAccessManager(this);

    m_serverAddress = serverAddress;
    m_serverPath = serverPath;
    m_serverPort = serverPort;
    QObject::connect(m_network, SIGNAL(authenticationRequired(QNetworkReply *, QAuthenticator *)), this,
                     SLOT(authenticationRequiredError(QNetworkReply *, QAuthenticator *)));

    m_runningRequests = 0;
    m_maxRunningRequests = 5;
}

BackendRestConnection::BackendRestConnection(int serverID, QVariantMap map, QObject *parent) :
    QObject(parent)
{
    if(map.contains("ServerID"))
    {
        m_serverID = map.value("ServerID").toInt();
    }
    else
    {
        m_serverID = serverID;
    }

    if(map.contains("RequestIDCounter"))
    {
        m_requestIDCounter = map.value("RequestIDCounter").toUInt();
    }
    else
    {
        m_requestIDCounter = 1;
    }

    if(map.contains("ServerAddress"))
    {
        m_serverAddress = map.value("ServerAddress").toString();
    }
    else
    {
        /// @note This default value is used only because of testing purposes. It should be removed in the final version!
        m_serverAddress = "http://192.168.0.222";
//        /// The Controller cannot operate properly without a server address so we call qFatal here
//        qFatal("ERROR, no server address found in controllerconf-file");
    }

    if(map.contains("ServerPath"))
    {
        m_serverPath = map.value("ServerPath").toString();
    }
    else
    {
        /// @note This default value is used only because of testing purposes. It should be removed in the final version!
        m_serverPath = "/APRestService.svc";
//        /// The Controller cannot operate properly without a server path so we call qFatal here
//        qFatal("ERROR, no server path found in controllerconf-file");
    }

    if(map.contains("ServerPort"))
    {
        m_serverPort = map.value("ServerPort").toInt();
    }
    else
    {
        /// @note This default value is used only because of testing purposes. It should be removed in the final version!
        m_serverPort = 81;
//        /// The Controller cannot operate properly without a server port so we call qFatal here
//        qFatal("ERROR, no server port found in controllerconf-file");
    }

    if(map.contains("UseOAuth"))
    {
        m_useOAuth = map.value("UseOAuth").toBool();
    }
    else
    {
        /// Because OAuth is only disabled in testing cases, we can pretty safely assume here that it should be enabled
        m_useOAuth = true;
    }

    if(map.contains("MaxRunningQueries"))
    {
        m_maxRunningRequests = map.value("MaxRunningQueries").toInt();
    }
    else if(map.contains("MaxRunningBackendQueries"))
    {
        m_maxRunningRequests = map.value("MaxRunningBackendQueries").toInt();
    }
    else
    {
        m_maxRunningRequests = 5;
    }

    if(map.contains("AuthServerUrl"))
    {
        m_authServerUrl = map.value("AuthServerUrl").toString();
    }
    else
    {
        m_authServerUrl = "http://194.136.85.118:81/WrapAuthenticate.ashx";
    }

//    if(map.contains("AuthClientID"))
//    {
//        m_authClientID = map.value("AuthClientID").toString();
//    }
//    else
//    {
//        m_authClientID = "ap";
        m_authClientID = "APClient";
//    }

//    if(map.contains("AuthClientSecret"))
//    {
//        m_authClientSecret = map.value("AuthClientSecret").toString();
//    }
//    else
//    {
//        m_authClientSecret = "073e6da251e5c6c792c340acacef6eec3e87941865ffd7e2f86a8190aad30e51";
        m_authClientSecret = "APPassword";
//    }

    m_tokenRequestPending = false;
    m_network = new QNetworkAccessManager(this);
    QObject::connect(m_network, SIGNAL(authenticationRequired(QNetworkReply *, QAuthenticator *)), this,
                     SLOT(authenticationRequiredError(QNetworkReply *, QAuthenticator *)));

    m_runningRequests = 0;
}


QVariantMap BackendRestConnection::toMap() const
{
    QVariantMap map;
    map.insert("ServerID", m_serverID);
    map.insert("ServerPath",m_serverPath);
    map.insert("ServerAddress",m_serverAddress);
    map.insert("ServerPort", m_serverPort);
    map.insert("UseOAuth", m_useOAuth);
    map.insert("RequestIDCounter", m_requestIDCounter);
    map.insert("MaxRunningBackendQueries", m_maxRunningRequests);
    map.insert("AuthServerUrl", m_authServerUrl.toString());
//    QJson::Serializer ser;
//    qDebug() << ser.serialize(json);
    return map;
}


void BackendRestConnection::requestToken(bool force)
{
    if(!m_useOAuth) return;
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

//    QNetworkRequest request(QUrl("https://agaidiac.accesscontrol.windows.net/v2/OAuth2-13"));
//    QNetworkRequest request(QUrl("http://194.136.85.118:81/WrapAuthenticate.ashx"));
    QNetworkRequest request(m_authServerUrl);
    request.setHeader(QNetworkRequest::ContentTypeHeader,"application/x-www-form-urlencoded");
//    QSslConfiguration config;
//    config.setProtocol(QSsl::SslV3);
    QByteArray data;
    QUrl values;


    values.addQueryItem("grant_type","client_credentials");
//    values.addQueryItem("client_id","APClient");
//    values.addQueryItem("client_secret","APPassword");
//    values.addQueryItem("scope", m_serverAddress + m_serverPath); /// Don't use the port number here


//    values.addQueryItem("client_id","ap");
//    values.addQueryItem("client_secret","073e6da251e5c6c792c340acacef6eec3e87941865ffd7e2f86a8190aad30e51");
//    values.addQueryItem("scope", m_serverAddress + m_serverPath); /// Don't use the port number here
    values.addQueryItem("client_id", m_authClientID);
    values.addQueryItem("client_secret", m_authClientSecret);
    values.addQueryItem("scope", m_serverAddress + m_serverPath); /// Don't use the port number here

//    values.addQueryItem("SelfSignedSWTModule.WrapUsername", "ap");
//    values.addQueryItem("SelfSignedSWTModule.WrapPassword", "073e6da251e5c6c792c340acacef6eec3e87941865ffd7e2f86a8190aad30e51");
//    values.addQueryItem("SelfSignedSWTModule.ServiceNamespace", "");
//    values.addQueryItem("SelfSignedSWTModule.ACSHostName", m_serverAddress.remove("http://", Qt::CaseInsensitive));
//    values.addQueryItem("SelfSignedSWTModule.TrustedAudience", m_serverAddress + m_serverPath);

    data = values.encodedQuery();
    m_tokenRequestPending = true;
    QNetworkReply *reply = m_network->post(request,data);
    connect(reply,SIGNAL(finished()),this,SLOT(receivedToken()));

    /// Used for embedded SSL error workaround
    connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));
}

void BackendRestConnection::receivedToken()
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
    QString str(reply->readAll());

    if(str.contains("access_token\":", Qt::CaseSensitive))
    {
        m_token = str;

        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Token received" << m_token;

        /// split string to get other data out (epoch time, etc..)
        QStringList list = str.split("&");

        foreach(QString s, list)
        {
            if(s.contains("ExpiresOn=",Qt::CaseSensitive))
            {
                /// get epoch time of when Token expires
//                m_tokenEpochStamp = s.remove("ExpiresOn=");
                m_tokenTimeStamp.setTime_t((s.remove("ExpiresOn=")).toInt());
//                timeStampLabel->setText("Token expires on: "+m_tokenTimeStamp.time().toString());
            }
        }
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Erroneous token received" << str;
    }
}

bool BackendRestConnection::isReplyOK(QNetworkReply *reply, QNetworkAccessManager::Operation operation)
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

    /// If this was a delete operation and the status code was 404 (or 410?) we return true because there is nothing to delete
    /// @todo Should we check if reply->error() == QNetworkReply::ContentNotFoundError ?
    /// @note What happens if the backend is down or something else? This seems a bit dangerous.
    /// @note We check status code 400 here at the moment as well, because the current REST interface cannot give proper status codes. This check should be removed when the cloud people have refactored the REST.
    if(operation == QNetworkAccessManager::DeleteOperation && (status == 400 || status == 404 || status == 410))
    {
        return true;
    }

    /// Check error
    if(reply->error() > 0)
    {
        /// Don't print ActionQueue not found errors
//        if((RESTRequestTypes)reply->property("RequestType").toInt() != GetAPActionQueue && status == 404)
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "REST Request error" << reply->errorString() << ", HTTP status code" << status;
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

void BackendRestConnection::getRequestFinished()
{
    /// Decrement m_runningRequests variable
    if(m_runningRequests > 0) m_runningRequests--;

//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Get request response received";
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    QJson::Parser jsonParser;
    QVariant responseData;
    QByteArray temp = reply->readAll();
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
//            qDebug() << temp;
            /// Parse response data into a QVariant object
            responseData = jsonParser.parse(temp, &ok);

            if(ok)
            {
                emit response(m_serverID, true, reply->property("RequestID").toUInt(), responseData);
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
            emit response(m_serverID, false, reply->property("RequestID").toUInt(), responseData);
        }
    }
}

void BackendRestConnection::putRequestFinished()
{
    /// Decrement m_runningRequests variable
    if(m_runningRequests > 0) m_runningRequests--;

    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();


    /// Check if the request was successful
    bool replyOK = isReplyOK(reply, QNetworkAccessManager::PutOperation);

    /// Check if there is a RequestID dynamic property set. If not then the user doesn't want a response
    if(reply->dynamicPropertyNames().contains("RequestID"))
    {
        emit response(m_serverID, replyOK, reply->property("RequestID").toUInt());
    }
}

void BackendRestConnection::postRequestFinished()
{
    /// Decrement m_runningRequests variable
    if(m_runningRequests > 0) m_runningRequests--;

    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

//    qDebug() << isReplyOK(reply, QNetworkAccessManager::PostOperation);

//    qDebug() << reply->readAll();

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

        emit response(m_serverID, replyOK, reply->property("RequestID").toUInt());
    }
}

void BackendRestConnection::deleteRequestFinished()
{
    /// Decrement m_runningRequests variable
    if(m_runningRequests > 0) m_runningRequests--;

    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    /// Check if there is a RequestID dynamic property set. If not then the user doesn't want a response
    if(reply->dynamicPropertyNames().contains("RequestID"))
    {
        /// Check if the request was successful
        bool replyOK = isReplyOK(reply, QNetworkAccessManager::DeleteOperation);
        emit response(m_serverID, replyOK, reply->property("RequestID").toUInt());
    }
}


void BackendRestConnection::authenticationRequiredError(QNetworkReply */*reply*/, QAuthenticator */*authenticator*/)
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Authentication required to the backend server.";
    /// @todo requestToken() ?
}

inline bool BackendRestConnection::newRequest(QNetworkRequest &request, QUrl url, bool bypassRequestCountCheck)
{
    if(m_useOAuth)
    {
        /// Check if the token will expire during the next minute
        if(m_tokenTimeStamp < m_tokenTimeStamp.currentDateTime().addSecs(60))
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Token expired/expiring, requesting a new one";
            requestToken(true);
            return false;
        }
        request.setRawHeader("Authorization", m_token.toAscii());
    }

    /// Check if there are already enough requests running
    /// @todo Can we increment the variable here or only after the actual request has been made?
    if(!bypassRequestCountCheck)
    {
        if(m_runningRequests >= m_maxRunningRequests) return false;
        else m_runningRequests++;
    }
    else m_runningRequests++;

    request.setUrl(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "New backend request. URL:" << url.toString();
    return true;
}

bool BackendRestConnection::putAP(QString apID, RestRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRestConnection::PutAP;
        request->parameters.append(QVariant(apID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP")))
    {

        QByteArray json = ("{ \"AP\" : " + apID + "}").toAscii();

        reply = m_network->put(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response parsing
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::putAPParameters(QString apID, const QByteArray &settings, RestRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRestConnection::PutAPParameters;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(settings));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID + "/Settings")))
    {
        reply = m_network->put(netreq, settings);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response parsing
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::getAPParameters(QString apID, RestRequest *request)
{
    if(request != 0)
    {
        request->requestType = BackendRestConnection::GetAPParameters;
        request->parameters.append(QVariant(apID));
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID + "/Parameters")))
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response parsing
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::getAPActionIDList(QString apID, RestRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRestConnection::GetAPActionIDList;
        request->parameters.append(QVariant(apID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID + "/ActionQueue")))
    {

        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response parsing
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::getAction(QString apID, const QString &actionID, RestRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRestConnection::GetAction;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(actionID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID + "/ActionQueue/" + actionID), true))
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response parsing
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::getActions(QString apID, const QString &minActionID, RestRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRestConnection::GetActions;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(minActionID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID + "/ActionQueue?min=" + minActionID), true))
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response parsing
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::getActions(QString apID, RestRequest *request)
{
    if(request != 0)
    {
        request->requestType = BackendRestConnection::GetActions;
        request->parameters.append(QVariant(apID));
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID + "/ActionQueue"), true))
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response parsing
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}


bool BackendRestConnection::deleteAction(QString apID, const QString &actionID, RestRequest *request)
{
    if(request != 0)
    {
        request->requestType = BackendRestConnection::DeleteAPAction;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(actionID));
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }


    QNetworkRequest netreq;
    QNetworkReply *reply;

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID + "/ActionQueue/" + actionID)))
    {
        reply = m_network->deleteResource(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(deleteRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::getDefaultTagParameters(QString apID, RestRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRestConnection::GetDefaultTagParameters;
        request->parameters.append(QVariant(apID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID + "/DefaultTagParameters")))
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}


bool BackendRestConnection::putNewTag(const QString &tagID, RestRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRestConnection::PutNewTag;
        request->parameters.append(QVariant(tagID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;

    QByteArray json = ("{ \"ID\" : " + tagID.toUpper() + "}").toAscii();

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/Tag")))
    {
        reply = m_network->put(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::putTag(const QString &tagID, qint8 rssi, double voltage, RestRequest *request)
{
    if(request != 0)
    {
//        request  = new RESTRequest;
        request->requestType = BackendRestConnection::PutTag;
        request->parameters.append(QVariant(tagID));
        request->parameters.append(QVariant(rssi));
        request->parameters.append(QVariant(voltage));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestIDCounter++;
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
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::putSCTag(const QString &tagID, qint8 rssi, double voltage, const QString &apID, quint8 currentScreen, quint16 currentRevNum, qint64 unixtime, const QVariantList locations, RestRequest *request)
{
    if(request != 0)
    {
        request->requestType = BackendRestConnection::PutSCTag;
        request->parameters.append(QVariant(tagID));
        request->parameters.append(QVariant(rssi));
        request->parameters.append(QVariant(voltage));
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(currentScreen));
        request->parameters.append(QVariant(currentRevNum));
        request->parameters.append(QVariant(unixtime));
        request->parameters.append(QVariant(locations));
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;


    QJson::Serializer serializer;
    QVariantMap temp;
    temp.insert("AccessPointId", apID);
    temp.insert("CurrentDisplayedScreen", currentScreen);
    temp.insert("RevisionNumber", currentRevNum);
    temp.insert("RSSI", rssi);
    temp.insert("UnixTime", unixtime);
    temp.insert("Voltage",voltage);
    temp.insert("Locations",locations);

    QByteArray json = serializer.serialize(temp);
//    qDebug() << "putSCTag json data: " << json;

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/Tag/" + tagID.toUpper())))
    {
        reply = m_network->put(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::putTagVoltage(const QString &tagID, double voltage, RestRequest *request)
{
    if(request != 0)
    {
//        request  = new RESTRequest;
        request->requestType = BackendRestConnection::PutTagVoltage;
        request->parameters.append(QVariant(tagID));
        request->parameters.append(QVariant(voltage));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;

    QByteArray json = ("{ \"Voltage\" : " + QString::number(voltage) + "}").toAscii();

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/Tag/" + tagID + "/Voltage")))
    {
        reply = m_network->put(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::putTagRSSIValue(const QString &tagID, qint8 rssi, RestRequest *request)
{
    if(request != 0)
    {
//         request  = new RESTRequest;
         request->requestType = BackendRestConnection::PutTagRSSIValue;
         request->parameters.append(QVariant(tagID));
         request->parameters.append(QVariant(rssi));
//        request->timestamp = QDateTime::currentDateTime();
         request->requestID = m_requestIDCounter++;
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
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::getAPTags(const QString &apID, RestRequest *request)
{
    if(request != 0)
    {
        request->requestType = BackendRestConnection::GetAPTags;
        request->parameters.append(QVariant(apID));
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/Tag/?AP=" + apID)))
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::getAllContent(QString apID, RestRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRestConnection::GetAllContent;
        request->parameters.append(QVariant(apID));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID + "/Content")))
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::getContent(QString apID, quint16 minSerialNo, RestRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRestConnection::GetContent;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(minSerialNo));
//        request->timestamp = QDateTime::currentDateTime();
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;
    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID + "/Content?min=" + QString::number(minSerialNo))))
    {
        reply = m_network->get(netreq);
        connect(reply,SIGNAL(finished()),this,SLOT(getRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64, qint64)));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::postRTLS(const QString &apID, const QString &tagID, const qint8 rssi, const int voltage, const QVariantMap &RTLSData, RestRequest *request)
{
    if(request != 0)
    {
        request->requestType = BackendRestConnection::PostRTLS;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(tagID));
        request->parameters.append(QVariant(rssi));
        request->parameters.append(QVariant(voltage));
        request->parameters.append(QVariant(RTLSData));
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QJson::Serializer serializer;
    QNetworkRequest netreq;
    QNetworkReply *reply;
    QVariantMap temp;
    temp.insert("AccessPointId", apID);
    temp.insert("TagId", tagID);
    if(voltage > 0) temp.insert("Voltage", voltage);
    temp.insert("Rssi", rssi);
    temp.insert("NmeaMessage", RTLSData);

    QByteArray json = serializer.serialize(temp);
//    qDebug() << json;

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + /*m_serverPath +*/ "/api/rtls")))
    {
        reply = m_network->post(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(postRequestFinished()));

        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::putGPSFix(const QString &apID, const QString &latitude, const QString &longitude, int fix, const QString &timestamp, RestRequest *request)
{
    if(request != 0)
    {
        request->requestType = BackendRestConnection::PutGPSFix;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(latitude));
        request->parameters.append(QVariant(longitude));
        request->parameters.append(QVariant(fix));
        request->parameters.append(QVariant(timestamp));
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QJson::Serializer serializer;
    QNetworkRequest netreq;
    QNetworkReply *reply;
    QVariantMap temp;
    temp.insert("Latitude", latitude);
    temp.insert("Longitude", longitude);
    temp.insert("GpsFixStatus", fix);
    temp.insert("Timestamp", timestamp);

    QByteArray json = serializer.serialize(temp);

//    qDebug() << "JSON DATA " << json;

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID + "/GpsFix")))
    {
        reply = m_network->put(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));

        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}


bool BackendRestConnection::postAPEvent(const QString &apID, Client::EventType eventType, const QString &message, const QString &details, RestRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRestConnection::PostAPEvent;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(eventType));
        request->parameters.append(QVariant(message));
        request->parameters.append(QVariant(details));
        request->requestID = m_requestIDCounter++;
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


        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::postTagEvent(const QString &tagID, const QString &apID, Client::EventType eventType, const QString &message, const QString &details, RestRequest *request)
{
    if(request != 0)
    {
//        request = new RESTRequest;
        request->requestType = BackendRestConnection::PostTagEvent;
        request->parameters.append(QVariant(tagID));
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(eventType));
        request->parameters.append(QVariant(message));
        request->parameters.append(QVariant(details));
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QNetworkRequest netreq;
    QNetworkReply *reply;

    QByteArray json = ( "{ \"AccessPointId\" : " + apID +
                       ", \"EventType\" : " + QString::number((int)eventType) +
                       ", \"Message\" : \"" + message).toAscii();

    if(details.isEmpty()) json.append("\"}");
    else json.append(("\", \"DetailedMessage\" : \"" + details + "\"}").toAscii());

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/Tag/" + tagID.toUpper() + "/Log")))
    {
        reply = m_network->post(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(postRequestFinished()));

        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::postRSSIRecords(const QString &apID, const QVariantList &rssiRecords, RestRequest *request)
{
    if(request != 0)
    {
        request->requestType = BackendRestConnection::PostRSSIRecords;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(rssiRecords));
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QJson::Serializer serializer;
    QNetworkRequest netreq;
    QNetworkReply *reply;
    QVariantMap temp;
    temp.insert("RssiRecords", rssiRecords);

    QByteArray json = serializer.serialize(temp);

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID.toUpper() + "/RssiRecord")))
    {
        reply = m_network->post(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(postRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::putAPRevision(const QString &apID, const quint16 latestRevision, RestRequest *request)
{
    if(request != 0)
    {
        request->requestType = BackendRestConnection::PutAPRevision;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(latestRevision));
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QJson::Serializer serializer;
    QNetworkRequest netreq;
    QNetworkReply *reply;
    QVariantMap temp;
    temp.insert("ContentRevision", latestRevision);

    QByteArray json = serializer.serialize(temp);

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID.toUpper() + "/Status")))
    {
        reply = m_network->put(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}

bool BackendRestConnection::putSCAPStatus(const QString &apID, const QVariantList &aps, const QVariantList &beacons, const quint16 latestRevision, RestRequest *request)
{
    if(request != 0)
    {
        request->requestType = BackendRestConnection::PutSCAPStatus;
        request->parameters.append(QVariant(apID));
        request->parameters.append(QVariant(aps));
        request->parameters.append(QVariant(beacons));
        request->parameters.append(QVariant(latestRevision));
        request->requestID = m_requestIDCounter++;
        request->pending   = false;
    }

    QJson::Serializer serializer;
    QNetworkRequest netreq;
    QNetworkReply *reply;
    QVariantMap temp;
    temp.insert("AccessPointRssi", aps);
    temp.insert("BeaconRssi", beacons);
    temp.insert("ContentRevision", latestRevision);

    QByteArray json = serializer.serialize(temp);

    if(newRequest(netreq, QUrl(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/AP/" + apID.toUpper() + "/Status")))
    {
        reply = m_network->put(netreq, json);
        connect(reply,SIGNAL(finished()),this,SLOT(putRequestFinished()));
        /// Ignore the self signed certificate error
        connect(reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslErrorHandler(QList<QSslError>)));

        /// Set Request ID property type for response
        if(request != 0)
        {
            QObject::connect(reply, SIGNAL(finished()), request, SLOT(finished()));
            request->pending     = true;
            reply->setProperty("RequestID", QVariant(request->requestID));
            request->reply       = reply;
        }
        return true;
    }
    else return false;
}


void BackendRestConnection::requestError(QNetworkReply::NetworkError error)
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

void BackendRestConnection::requestSslError(QList<QSslError> errorList)
{
    foreach(QSslError error, errorList)
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "SSL error:" << error.errorString();
    }
}


bool BackendRestConnection::unCompressResponse(QByteArray &data)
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

void BackendRestConnection::sslErrorHandler(/*QNetworkReply *qnr, */const QList<QSslError> &errlist)
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());

//    qDebug() << "SSL errors:";
//    foreach(QSslError error, errlist)
//    {
//        int i = error.error();
//        qDebug() << i << ":" << error.errorString();
//    }

    /// Check if the errors are ignorable
    if(errlist.count() == 3)
    {
        foreach(QSslError error, errlist)
        {
            if(error.error() != QSslError::UnableToGetLocalIssuerCertificate &&
               error.error() != QSslError::UnableToVerifyFirstCertificate    &&
               error.error() != QSslError::HostNameMismatch)
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Unignorable ssl error found in list, don't call ignoreSslErrors";
                return;    /// Unignorable ssl error found in list, don't call ignoreSslErrors
            }
        }
        reply->ignoreSslErrors(errlist);
    }
    else qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Unignorable ssl error found in list, don't call ignoreSslErrors";
}


