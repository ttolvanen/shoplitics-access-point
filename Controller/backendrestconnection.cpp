#include "backendrestconnection.h"


BackendRestConnection::BackendRestConnection(QString serverAddress, int serverPort, QString serverPath,
                                             QUrl authServerUrl, QString authClientID, QString authClientSecret, QObject *parent) :
    QObject(parent), m_requestCache("request_cache")
{
    m_useOAuth = false;
    m_tokenRequestPending = false;
    m_network = new QNetworkAccessManager(this);

    m_serverAddress = serverAddress;
    m_serverPath = serverPath;
    m_serverPort = serverPort;
//    QObject::connect(m_network, SIGNAL(finished(QNetworkReply *)), SLOT(requestFinished(QNetworkReply *)));
    QObject::connect(m_network, SIGNAL(authenticationRequired(QNetworkReply *, QAuthenticator *)), this,
                     SLOT(authenticationRequiredError(QNetworkReply *, QAuthenticator *)));

//    m_runningRequestCount = 0;
    m_maxRunningRequests = 5;
    m_maxPendingBackendRequests = 40;
    m_restRequestTimeout = 20000;
    m_maxRequestTries = 30;

    m_requestTimer = new QTimer(this);
    m_requestTimer->setInterval(200);
    QObject::connect(m_requestTimer, SIGNAL(timeout()), this, SLOT(startNextRequest()));
    m_requestTimer->start();

    m_authServerUrl     = authServerUrl;
    m_authClientID      = authClientID;
    m_authClientSecret  = authClientSecret;

    m_lastRequestSent   = QDateTime::currentDateTimeUtc();
    m_minAllowedRequestInterval = 120;  ///< 120 seconds == 2 minutes

    loadRequestsFromDisk();
}


BackendRestConnection::BackendRestConnection(QString serverAddress, int serverPort, QString serverPath, QObject *parent) :
    QObject(parent), m_requestCache("request_cache")
{
    m_useOAuth = false;
    m_tokenRequestPending = false;
    m_network = new QNetworkAccessManager(this);

    m_serverAddress = serverAddress;
    m_serverPath = serverPath;
    m_serverPort = serverPort;
    QObject::connect(m_network, SIGNAL(authenticationRequired(QNetworkReply *, QAuthenticator *)), this,
                     SLOT(authenticationRequiredError(QNetworkReply *, QAuthenticator *)));

    m_requestTimer = new QTimer(this);
    m_requestTimer->setInterval(200);
    QObject::connect(m_requestTimer, SIGNAL(timeout()), this, SLOT(startNextRequest()));
    m_requestTimer->start();

//    m_runningRequestCount = 0;
    m_maxRunningRequests = 5;
    m_maxPendingBackendRequests = 40;
    m_restRequestTimeout = 20000;
    m_maxRequestTries = 30;

    m_lastRequestSent   = QDateTime::currentDateTimeUtc();
    m_minAllowedRequestInterval = 120;  ///< 120 seconds == 2 minutes

    loadRequestsFromDisk();
}

BackendRestConnection::BackendRestConnection(const QVariantMap &map, QObject *parent) :
    QObject(parent), m_requestCache("request_cache")
{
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

//    if(map.contains("UseOAuth"))
//    {
//        m_useOAuth = map.value("UseOAuth").toBool();
//    }
//    else
//    {
//        /// Because OAuth is only disabled in testing cases, we can pretty safely assume here that it should be enabled
//        m_useOAuth = true;
//    }
    /// Try without authentication at first, only turn it on if the backend responds with auth required
    m_useOAuth = false;

    if(map.contains("MaxRunningBackendQueries"))
    {
        m_maxRunningRequests = map.value("MaxRunningBackendQueries").toInt();
    }
    else
    {
        m_maxRunningRequests = 5;
    }

    if(map.contains("MaxPendingBackendQueries"))
    {
        m_maxPendingBackendRequests = map.value("MaxPendingBackendQueries").toInt();
    }
    else
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: \"MaxPendingBackendQueries\" parameter not found in the parameter file, using default value";
        emit rawOutput("WARNING: \"MaxPendingBackendQueries\" parameter not found in the parameter file, using default value");
        m_maxPendingBackendRequests = 20;
    }

    if(map.contains("BackendQueryTimeout"))
    {
        m_restRequestTimeout = map.value("BackendQueryTimeout").toInt() * 1000;
    }
    else
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: \"BackendQueryTimeout\" parameter not found in the parameter file, using default value";
        emit rawOutput("WARNING: \"BackendQueryTimeout\" parameter not found in the parameter file, using default value");
        m_restRequestTimeout = 20000;
    }

    if(map.contains("MaxBackendRequestTries"))
    {
        m_maxRequestTries = map.value("MaxBackendRequestTries").toInt();
    }
    else
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: \"MaxBackendRequestTries\" parameter not found in the parameter file, using default value";
        emit rawOutput("WARNING: \"MaxBackendRequestTries\" parameter not found in the parameter file, using default value");
        m_maxRequestTries = 30;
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

    m_requestTimer = new QTimer(this);
    if(map.contains("MinimumBackendQueryInterval"))
    {
        m_requestTimer->setInterval(map.value("MinimumBackendQueryInterval").toInt());
    }
    else
    {
        m_requestTimer->setInterval(200);
    }
    QObject::connect(m_requestTimer, SIGNAL(timeout()), this, SLOT(startNextRequest()));
    m_requestTimer->start();

    m_tokenRequestPending = false;
    m_network = new QNetworkAccessManager(this);
    QObject::connect(m_network, SIGNAL(authenticationRequired(QNetworkReply *, QAuthenticator *)), this,
                     SLOT(authenticationRequiredError(QNetworkReply *, QAuthenticator *)));

    m_lastRequestSent   = QDateTime::currentDateTimeUtc();
    m_minAllowedRequestInterval = 120;  ///< 120 seconds == 2 minutes

    loadRequestsFromDisk();
}

BackendRestConnection::~BackendRestConnection()
{
    /// Close the request cache file
    m_requestCache.close();
}

QVariantMap BackendRestConnection::toMap()
{
    QVariantMap map;
    map.insert("ServerPath",m_serverPath);
    map.insert("ServerAddress",m_serverAddress);
    map.insert("ServerPort", m_serverPort);
    map.insert("UseOAuth", m_useOAuth);
    map.insert("MaxPendingBackendQueries", m_maxPendingBackendRequests);
    map.insert("MaxRunningBackendQueries", m_maxRunningRequests);
    map.insert("BackendQueryTimeout", m_restRequestTimeout/1000);
    map.insert("AuthServerUrl", m_authServerUrl.toString());
    map.insert("MaxBackendRequestTries", m_maxRequestTries);
    map.insert("MinimumBackendQueryInterval", m_requestTimer->interval());

    /// Save requests to separate file
    saveAllRequestsToDisk();
/*
    QVariantList tempList;
    foreach(RestRequest *req, m_requestQueue)
    {
        /// Don't insert get Action requests
        if(req->type() != GetAPActions && req->type() != GetAllAPActions)
        {
            tempList.append(req->toMap());
        }
    }
    /// We need to add the requests in the m_runningRequestsList as well
    foreach(RestRequest *req, m_runningRequestsList)
    {
        /// Don't insert get Action requests
        if(req->type() != GetAPActions && req->type() != GetAllAPActions)
        {
            tempList.append(req->toMap());
        }
    }

    map.insert("BackendRequests", tempList);
    */
    return map;
}


void BackendRestConnection::requestToken(bool force)
{
    if(!force && !m_useOAuth) return;
    m_useOAuth = true;  /// This is done so that if the requestToken is called with force == true && m_useOAuth == false, m_useOAuth is set to true
    /// Check if there is already a pending token request
    if(m_tokenRequestPending)
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "There is a pending OAuth token request, aborting";
        emit rawOutput("There is a pending OAuth token request, aborting");
        return;
    }
    /// Forced request are done regardless of expiration time
    if(!force)
    {
        if(m_tokenTimeStamp.time() > m_tokenTimeStamp.currentDateTime().time())
        {
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Token has not expired yet";
            emit rawOutput("Token has not expired yet");
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Time Left: " <<
//                        (m_tokenTimeStamp.toTime_t() - m_tokenTimeStamp.currentDateTime().toTime_t()) << "seconds";
            emit rawOutput("Time Left: " + QString::number(m_tokenTimeStamp.toTime_t() - m_tokenTimeStamp.currentDateTime().toTime_t()) + " seconds");
            return;
        }
    }

    QNetworkRequest request(m_authServerUrl);
    request.setHeader(QNetworkRequest::ContentTypeHeader,"application/x-www-form-urlencoded");
    QByteArray data;
    QUrl values;


    values.addQueryItem("grant_type","client_credentials");
    values.addQueryItem("client_id", m_authClientID);
    values.addQueryItem("client_secret", m_authClientSecret);
    values.addQueryItem("scope", m_serverAddress + m_serverPath); /// Don't use the port number here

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
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error while requesting new OAuth token:" << reply->errorString() << "HTTP Status Code: " <<
//                    reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toString();
        emit rawOutput("Error while requesting new OAuth token: " + reply->errorString() + " HTTP Status Code: " +
                        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toString());
        m_useOAuth = false; /// Try once without the token
        return;
    }
    QByteArray temp(reply->readAll());

    QJson::Parser parser;
    bool ok;
    QVariantMap tokenJson = parser.parse(temp, &ok).toMap();

    if(!ok)
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Erroneous token received" << temp;
        emit rawOutput("Erroneous token received" + temp);
        m_useOAuth = false; /// Try once without the token
        return;
    }

    if(tokenJson.contains("access_token"))
    {
        m_token = temp;

//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Token received" << m_token;
        emit rawOutput("Token received" /*+ m_token*/);

        /// Parse expiration time
        QString str = tokenJson.value("access_token").toString();

        /// Just in case (?)
        str = QUrl::fromPercentEncoding(str.toAscii());

        /// split string to get other data out (epoch time, etc..)
        QStringList list = str.split("&");

        foreach(QString s, list)
        {
            if(s.contains("ExpiresOn=",Qt::CaseSensitive))
            {
                /// get epoch time of when Token expires
                uint temptime = (s.remove("ExpiresOn=")).toUInt();
                /// Check if parsing was successful
                if(temptime > 0)
                {
                    m_tokenTimeStamp.setTime_t(temptime);
//                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "New token expiration datetime" << m_tokenTimeStamp.toString("dd.MM yyyy HH:mm:ss");
                    emit rawOutput("New token expiration datetime" + m_tokenTimeStamp.toString("dd.MM yyyy HH:mm:ss"));
                }
                else
                {
                    m_useOAuth = false; /// Try once without the token
                    return;
                }
            }
        }
    }
    else
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Erroneous token received" << m_token;
        emit rawOutput("Erroneous token received" + m_token);
        m_useOAuth = false; /// Try once without the token
    }
}

bool BackendRestConnection::isReplyOK(QNetworkReply *reply, QNetworkAccessManager::Operation operation)
{
    /// Check the request type
    if(reply->operation() != operation)
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Wrong request type.";
        emit rawOutput("Error. Wrong request type");
        return false;
    }

    int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

    /// Check if there was something wrong with the authentication (OAuth token expired)
    if(status == 401)
    {
        /// We apparently need authentication, turn it on
        m_useOAuth = true;
        requestToken(true);
    }

    /// If this was a delete operation and the status code was 404 (or 410?) we return true because there is nothing to delete
    /// @todo Should we check if reply->error() == QNetworkReply::ContentNotFoundError ?
    /// @note What happens if the backend is down or something else? This seems a bit dangerous.
    if(operation == QNetworkAccessManager::DeleteOperation && (status == 404 || status == 410))
    {
        return true;
    }

    /// Check error
    if(reply->error() > 0)
    {
        /// Don't print ActionQueue not found errors
//        if((RESTRequestTypes)reply->property("RequestType").toInt() != GetAPActionQueue && status == 404)
        {
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "REST Request error" << reply->errorString() << ", HTTP status code" << status;
            emit rawOutput("REST Request error " + reply->errorString() + ", HTTP status code " + QString::number(status));
        }
        return false;
    }


    if(status >= 200 && status <= 226)  /// Success
    {
        return true;
    }
    else
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "REST Request error. Request failed. HTTP Status code:" << status;
        emit rawOutput("REST Request error. Request failed. HTTP Status code:" + QString::number(status));
        return false;
    }
}

void BackendRestConnection::getRequestFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    /// Find the corresponding RestRequest object and remove it from the list
    RestRequest *request = 0;
    for(int i = 0; i < m_runningRequestsList.size(); i++)
    {
        if(m_runningRequestsList.at(i)->qNetworkReply() == reply)
        {
            /// Request found, remove it fom the list
            request = m_runningRequestsList.takeAt(i);
            break;  ///< Get out of the loop
        }
    }

    if(request == 0)
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "FATAL ERROR. Could not find the done RestRequest in the m_runningRequestsList!";
        emit rawOutput("FATAL ERROR. Could not find the done RestRequest in the m_runningRequestsList!");
        return;
    }

    QByteArray temp = reply->readAll();

    /// Check if the request was successful
    if(isReplyOK(reply, request->operation()))
    {
        /// Parse response data into a QVariant object
        bool ok;
        QJson::Parser jsonParser;
        QVariant responseData = jsonParser.parse(temp, &ok);

        if(ok)
        {
            emit response(request->type(), responseData);
        }
        else
        {
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "An error occurred during parsing a response from the backend on line "
//                                                                                << QString::number(jsonParser.errorLine()) << jsonParser.errorString();
            emit rawOutput("An error occurred during parsing a response from the backend on line "
                           + QString::number(jsonParser.errorLine()) + jsonParser.errorString());
        }

        /// Delete the request object
        delete request;
    }
    else
    {
        /// Error occurred
//        qDebug() << temp;
        emit rawOutput(temp);

        if(request->type() == GetAPActions || request->type() == GetAllAPActions)
        {
            /// Check if we can just delete the request here and let the Core do the "retrying"
            if(m_restRequestTimeout > *m_actionQueryInterval)
            {
                delete request;
            }
            else
            {
                // /// Insert the request object to the front of the m_requestQueue so that it will get started when the startNextRequest() is called
                /// @todo Should we check if the queue is full?
//                m_requestQueue.prepend(request);
                /// Actually we put the request to the back of the queue so that crappy requests don't stop the handling of any other requests
                m_requestQueue.append(request);
            }
        }
        else
        {
            // /// Insert the request object to the front of the m_requestQueue so that it will get started when the startNextRequest() is called
            /// @todo Should we check if the queue is full?
//            m_requestQueue.prepend(request);
            /// Actually we put the request to the back of the queue so that crappy requests don't stop the handling of any other requests
            m_requestQueue.append(request);
        }
    }
    emit status(m_requestQueue, m_runningRequestsList);
}

void BackendRestConnection::putRequestFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    /// Find the corresponding RestRequest object and remove it from the list
    RestRequest *request = 0;
    for(int i = 0; i < m_runningRequestsList.size(); i++)
    {
        if(m_runningRequestsList.at(i)->qNetworkReply() == reply)
        {
            /// Request found, remove it fom the list
            request = m_runningRequestsList.takeAt(i);
            break;  ///< Get out of the loop
        }
    }

    if(request == 0)
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "FATAL ERROR. Could not find the done RestRequest in the m_runningRequestsList!";
        emit rawOutput("FATAL ERROR. Could not find the done RestRequest in the m_runningRequestsList!");
        return;
    }

    /// Check if the request was successful
    if(isReplyOK(reply, request->operation()))
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "URL:" << request->url().toString() << "PUT done";
//        emit rawOutput(request->url().toString() + " PUT done");
//        delete request;
    }
    else
    {
        QByteArray temp = reply->readAll();
        /// Error occurred
//        qDebug() << temp;
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "URL:" << request->url().toString() << "PUT failed" << temp;
        emit rawOutput(request->url().toString() + " PUT failed " + temp);

        /// Retry only if status code was 0
        if(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 0)
        {
            // /// Insert the request object to the front of the m_requestQueue so that it will get started when the startNextRequest() is called
            /// @todo Should we check if the queue is full?
//            m_requestQueue.prepend(request);
            /// Actually we put the request to the back of the queue so that crappy requests don't stop the handling of any other requests
            m_requestQueue.append(request);
            emit status(m_requestQueue, m_runningRequestsList);
            return;
        }
    }
    emit response(request->type());
    delete request;
    emit status(m_requestQueue, m_runningRequestsList);
}

void BackendRestConnection::postRequestFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    /// Find the corresponding RestRequest object and remove it from the list
    RestRequest *request = 0;
    for(int i = 0; i < m_runningRequestsList.size(); i++)
    {
        if(m_runningRequestsList.at(i)->qNetworkReply() == reply)
        {
            /// Request found, remove it fom the list
            request = m_runningRequestsList.takeAt(i);
            break;  ///< Get out of the loop
        }
    }

    if(request == 0)
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "FATAL ERROR. Could not find the done RestRequest in the m_runningRequestsList!";
        emit rawOutput("FATAL ERROR. Could not find the done RestRequest in the m_runningRequestsList!");
        return;
    }

    /// Check if the request was successful
    if(isReplyOK(reply, request->operation()))
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "URL:" << request->url().toString() << "POST done";
    }
    else
    {
        QByteArray temp = reply->readAll();
        /// Error occurred
//        qDebug() << temp;
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "URL:" << request->url().toString() << "POST failed" << temp;
        emit rawOutput(request->url().toString() + " POST failed " + temp);

        /// Retry only if status code was 0
        /// Rtls requests are retried always except when the status code == 400 (Bad request)
        if((request->type() == BackendRestConnection::PostRtls && reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 400)
            || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 0)
        {
            // /// Insert the request object to the front of the m_requestQueue so that it will get started when the startNextRequest() is called
            /// @todo Should we check if the queue is full?
//            m_requestQueue.prepend(request);
            /// Actually we put the request to the back of the queue so that crappy requests don't stop the handling of any other requests
            m_requestQueue.append(request);
            emit status(m_requestQueue, m_runningRequestsList);
            return;
        }
    }
    emit response(request->type());
    emit status(m_requestQueue, m_runningRequestsList);
    delete request;
}

void BackendRestConnection::deleteRequestFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    /// Find the corresponding RestRequest object and remove it from the list
    RestRequest *request = 0;
    for(int i = 0; i < m_runningRequestsList.size(); i++)
    {
        if(m_runningRequestsList.at(i)->qNetworkReply() == reply)
        {
            /// Request found, remove it fom the list
            request = m_runningRequestsList.takeAt(i);
            break;  ///< Get out of the loop
        }
    }

    if(request == 0)
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "FATAL ERROR. Could not find the done RestRequest in the m_runningRequestsList!";
        emit rawOutput("FATAL ERROR. Could not find the done RestRequest in the m_runningRequestsList!");
        return;
    }

    /// Check if the request was successful
    if(isReplyOK(reply, request->operation()))
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "URL:" << request->url().toString() << "DELETE done";
        emit response(request->type(), request->metaData());    ///< metaData (should) contain the value that was deleted (ActionID)
        emit status(m_requestQueue, m_runningRequestsList);
        delete request;
    }
    else
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "URL:" << request->url().toString() << "DELETE request";
        emit rawOutput(request->url().toString() + " DELETE request");
        QByteArray temp = reply->readAll();
        /// Error occurred
//        qDebug() << temp;
        emit rawOutput(temp);

        // /// Insert the request object to the front of the m_requestQueue so that it will get started when the startNextRequest() is called
        /// @todo Should we check if the queue is full?
//        m_requestQueue.prepend(request);
        /// Actually we put the request to the back of the queue so that crappy requests don't stop the handling of any other requests
        m_requestQueue.append(request);
        emit status(m_requestQueue, m_runningRequestsList);
    }
}


void BackendRestConnection::authenticationRequiredError(QNetworkReply */*reply*/, QAuthenticator */*authenticator*/)
{
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Authentication required to the backend server.";
    emit rawOutput("Error. Authentication required to the backend server");
    /// @todo requestToken() ?
}

inline bool BackendRestConnection::newRequest(QNetworkRequest &request, QUrl url, bool bypassRequestCountCheck)
{
    if(m_useOAuth)
    {
        /// Check if the token will expire during the next minute
        if(m_tokenTimeStamp < m_tokenTimeStamp.currentDateTime().addSecs(60))
        {
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Current token expiration datetime" << m_tokenTimeStamp.toString("dd.MM yyyy HH:mm:ss.zzz");
            emit rawOutput("Current token expiration datetime " + m_tokenTimeStamp.toString("dd.MM yyyy HH:mm:ss.zzz"));
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Token expired/expiring, requesting a new one";
            emit rawOutput("Token expired/expiring, requesting a new one");
            requestToken(true);
            return false;
        }
        request.setRawHeader("Authorization", m_token);
    }

    /// Check if there are already enough requests running
    if(!bypassRequestCountCheck)
    {
        if(m_runningRequestsList.size() >= m_maxRunningRequests) return false;
    }

    /// Our POST requests SHOULD be ok for pipelining
//    if(request.operation() != QNetworkAccessManager::PostOperation) /// No pipelining for POSTs
//    {
        request.setAttribute(QNetworkRequest::HttpPipeliningAllowedAttribute, true);
//    }
    request.setUrl(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "New backend request. URL:" << url.toString();
    return true;
}

/******************************************************* Request methods *******************************************************/

bool BackendRestConnection::getActions(const QString &minActionID)
{
//    /// Check if the m_requestQueue is full
//    if(m_requestQueue.size() >= m_maxBackendRequests) return false;

    /// Check if there already is an ActionQueue request
    foreach(RestRequest *request, m_requestQueue)
    {
        if(request->type() == BackendRestConnection::GetAPActions
           || request->type() == BackendRestConnection::GetAllAPActions)
            return true;    ///< Should this be false?
    }

    foreach(RestRequest *request, m_runningRequestsList)
    {
        if(request->type() == BackendRestConnection::GetAPActions
           || request->type() == BackendRestConnection::GetAllAPActions)
            return true;    ///< Should this be false?
    }

    QUrl url(urlBase() + "/actionqueue?min=" + minActionID);
    RestRequest *request = new RestRequest(QNetworkAccessManager::GetOperation, BackendRestConnection::GetAPActions, url, true);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    /// These requests should always be done as soon as possible so we insert this to the front of the queue
    m_requestQueue.prepend(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}

bool BackendRestConnection::getAllActions()
{
//    /// Check if the m_requestQueue is full
//    if(m_requestQueue.size() >= m_maxBackendRequests) return false;

    /// Check if there already is an ActionQueue request
    foreach(RestRequest *request, m_requestQueue)
    {
        if(request->type() == BackendRestConnection::GetAPActions
           || request->type() == BackendRestConnection::GetAllAPActions)
            return true;    ///< Should this be false?
    }

    foreach(RestRequest *request, m_runningRequestsList)
    {
        if(request->type() == BackendRestConnection::GetAPActions
           || request->type() == BackendRestConnection::GetAllAPActions)
            return true;    ///< Should this be false?
    }


    QUrl url(urlBase() + "/actionqueue");
    RestRequest *request = new RestRequest(QNetworkAccessManager::GetOperation, BackendRestConnection::GetAllAPActions, url, true);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    /// These requests should always be done as soon as possible so we insert this to the front of the queue
    m_requestQueue.prepend(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}


bool BackendRestConnection::deleteAction(const QString &actionID)
{
    /// Check if the m_requestQueue is full
//    if(m_requestQueue.size() >= m_maxPendingBackendRequests) return false;
    QUrl url(urlBase() + "/actionqueue/" + actionID);
    RestRequest *request = new RestRequest(QNetworkAccessManager::DeleteOperation, BackendRestConnection::DeleteAPAction, url);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    request->setMetaData(QVariant(actionID));   ///< Set metaData parameter so the Core knows what Actions was deleted when response signal is emitted
    m_requestQueue.enqueue(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}

bool BackendRestConnection::getContent(quint16 minRevisionNo)
{
    /// Check if the m_requestQueue is full
    if(m_requestQueue.size() >= m_maxPendingBackendRequests) return false;
    QUrl url(urlBase() + "/content?minimumRevision=" + QString::number(minRevisionNo));
    RestRequest *request = new RestRequest(QNetworkAccessManager::GetOperation, BackendRestConnection::GetContent, url);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    m_requestQueue.enqueue(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}

/// @note Should be renamed to getNewContent?
bool BackendRestConnection::getAllContent()
{
    /// Check if the m_requestQueue is full
    if(m_requestQueue.size() >= m_maxPendingBackendRequests) return false;
    QUrl url(urlBase() + "/content");
    RestRequest *request = new RestRequest(QNetworkAccessManager::GetOperation, BackendRestConnection::GetAllAPActions, url);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    m_requestQueue.enqueue(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}

bool BackendRestConnection::postRssiRecords(const QVariantList &rssiRecords)
{
    /// Check if the m_requestQueue is full
    if(m_requestQueue.size() >= m_maxPendingBackendRequests) return false;

    QVariantMap temp;
    temp.insert("RssiRecords", rssiRecords);

    QUrl url(urlBase() + "/rssirecord");

    RestRequest *request = new RestRequest(QNetworkAccessManager::PostOperation, BackendRestConnection::PostRssiRecords, url, temp);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    m_requestQueue.enqueue(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}

bool BackendRestConnection::putTagStatus(const QString &tagID, const QVariantMap &status)
{
    /// Check if the m_requestQueue is full
    if(m_requestQueue.size() >= m_maxPendingBackendRequests) return false;

    QUrl url(urlBase() + "/tags/" + tagID.toUpper() + "/status");

    RestRequest *request = new RestRequest(QNetworkAccessManager::PutOperation, BackendRestConnection::PutTagStatus, url, status);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    m_requestQueue.enqueue(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}

bool BackendRestConnection::postTagEvent(const QString &tagID, Client::EventType eventType, const QString &message, const QString &details)
{
    /// Check if the m_requestQueue is full
    if(m_requestQueue.size() >= m_maxPendingBackendRequests) return false;

    QVariantMap temp;
    temp.insert("AccessPointId", m_apId);
    temp.insert("EventType", int(eventType));
    temp.insert("Message", message);
    if(!details.isEmpty())
    {
        temp.insert("DetailedMessage", details);
    }

    QUrl url(urlBase() + "/tags/" + tagID.toUpper() + "/log");

    RestRequest *request = new RestRequest(QNetworkAccessManager::PostOperation, BackendRestConnection::PostTagEvent, url, temp);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    m_requestQueue.enqueue(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}

bool BackendRestConnection::getAp()
{
    /// Check if the m_requestQueue is full
    if(m_requestQueue.size() >= m_maxPendingBackendRequests) return false;
    /// Check if there already is a GetAp request in the queue
    foreach(RestRequest *req, m_requestQueue)
    {
        if(req->type() == BackendRestConnection::GetAp)
        {
            return true;
        }
    }

    QUrl url(urlBase() + "/");
    RestRequest *request = new RestRequest(QNetworkAccessManager::GetOperation, BackendRestConnection::GetAp, url);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    m_requestQueue.enqueue(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}

bool BackendRestConnection::postApEvent(Client::EventType eventType, const QString &message, const QString &details)
{
    /// Check if the m_requestQueue is full
    if(m_requestQueue.size() >= m_maxPendingBackendRequests) return false;

    QVariantMap temp;
    temp.insert("AccessPointId", m_apId);
    temp.insert("EventType", int(eventType));
    temp.insert("Message", message);
    if(!details.isEmpty())
    {
        temp.insert("DetailedMessage", details);
    }

    QUrl url(urlBase() + "/log");

    RestRequest *request = new RestRequest(QNetworkAccessManager::PostOperation, BackendRestConnection::PostApEvent, url, temp);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    m_requestQueue.enqueue(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}


bool BackendRestConnection::putApStatus(const QVariantMap &status)
{
    /// Check if the m_requestQueue is full
    /// @todo Should this check be after the for-loop?
    if(m_requestQueue.size() >= m_maxPendingBackendRequests) return false;

    /// Remove older similar requests from the request queue, we only need the request with the most current info
    for(int i = 0; i < m_requestQueue.size(); i++)
    {
        if(m_requestQueue.at(i)->type() == BackendRestConnection::PutApStatus)
        {
            delete m_requestQueue.takeAt(i);    /// Delete obsolete request object
            i--;    /// Decrement because we removed one request from the queue @todo Should change this to a while loop...
        }
    }

    QUrl url(urlBase() + "/status");

    RestRequest *request = new RestRequest(QNetworkAccessManager::PutOperation, BackendRestConnection::PutApStatus, url, status);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    m_requestQueue.enqueue(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}

bool BackendRestConnection::postRtls(QVariantList &rtlsData)
{
    /// Check if the m_requestQueue is full
    //if(m_requestQueue.size() >= m_maxPendingBackendRequests) return false;

    QVariantMap root;
    QVariantList dataList;
    RestRequest *request = 0;
    ///// Check if there is a pending Rtls Request that we could add the new data to
    //foreach (RestRequest *req, m_requestQueue)
    //{
        //if(req->type() == BackendRestConnection::PostRtls)
        //{
            //dataList = req->rawData().toMap().value("RtlsMessages").toList();
            ///// Check if there is room for more data in the request
            ///// @todo check the data size instead of the list length
            //if(dataList.length() < 6)
            //{
                //request = req;
                //break;      /// Get out of foreach
            //}
            //else
            //{
                //dataList.clear();
            //}
        //}
    //}

    QVariantMap temp;
    temp.insert("AccessPointId", m_apId);
    temp.insert("Beacons", rtlsData);
//    temp.insert("UnixTime",  QDateTime::currentDateTimeUtc().toTime_t());
    temp.insert("UnixTime",  QDateTime::currentMSecsSinceEpoch());
    dataList.append(temp);
    root.insert("RtlsMessages", dataList);

    QUrl url(urlBase() + "/rtls");

    ///// If a pending request was not found create a new one and add it to the queue
    //if(request == 0)
    //{
        //request = new RestRequest(QNetworkAccessManager::PostOperation, BackendRestConnection::PostRtls, url, root);
        //QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
        //m_requestQueue.enqueue(request);
    //}
    //else
    //{
        ///// If a pending request was found replace the data
        //request->setData(root);
    //}
    enqueueRequest(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}

bool BackendRestConnection::postBeaconRssiMeasurementResults(QVariantList &rssiData)
{
    /// Check if the m_requestQueue is full
    if(m_requestQueue.size() >= m_maxPendingBackendRequests) return false;

    QVariantMap temp;
    temp.insert("AccessPointId", m_apId);
    temp.insert("Beacons", rssiData);
    temp.insert("UnixTime",  QDateTime::currentDateTimeUtc().toTime_t());

    QUrl url(urlBase() + "/BeaconRssiMeasurement");

    RestRequest *request = new RestRequest(QNetworkAccessManager::PostOperation, BackendRestConnection::PostBeaconRssiMeasurementResults, url, temp);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    m_requestQueue.enqueue(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}

/*** Old request methods. These are preserved for backwards compatibility ***/

bool BackendRestConnection::getApTags()
{
    /// Check if the m_requestQueue is full
    if(m_requestQueue.size() >= m_maxPendingBackendRequests) return false;
    QUrl url(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/Tag/?AP=" + m_apId);
    RestRequest *request = new RestRequest(QNetworkAccessManager::GetOperation, BackendRestConnection::GetApTags, url);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    m_requestQueue.enqueue(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}

bool BackendRestConnection::postP2D(const QString &tagID, const qint8 rssi, const int voltage, const QVariantMap &RTLSData)
{
    /// Check if the m_requestQueue is full
    if(m_requestQueue.size() >= m_maxPendingBackendRequests) return false;

    QVariantMap temp;
    temp.insert("AccessPointId", m_apId);
    temp.insert("TagId", tagID);
    if(voltage > 0) temp.insert("Voltage", voltage);
    temp.insert("Rssi", rssi);
    temp.insert("NmeaMessage", RTLSData);

    QUrl url(m_serverAddress + ":" + QString::number(m_serverPort) + "/api/rtls");

    RestRequest *request = new RestRequest(QNetworkAccessManager::PostOperation, BackendRestConnection::PostP2D, url, temp);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    m_requestQueue.enqueue(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}

bool BackendRestConnection::putGpsFix(const QString &latitude, const QString &longitude, int fix, const QString &timestamp)
{
    /// Check if the m_requestQueue is full
    if(m_requestQueue.size() >= m_maxPendingBackendRequests) return false;

    QVariantMap temp;
    temp.insert("Latitude", latitude);
    temp.insert("Longitude", longitude);
    temp.insert("GpsFixStatus", fix);
    temp.insert("Timestamp", timestamp);

    QUrl url(m_serverAddress + ":" + QString::number(m_serverPort) + m_serverPath + "/accesspoint/" + m_apId + "/GpsFix");

    RestRequest *request = new RestRequest(QNetworkAccessManager::PutOperation, BackendRestConnection::PutApStatus, url, temp);
    QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
    m_requestQueue.enqueue(request);
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Pending requests" << m_requestQueue.size();
    emit rawOutput("Pending requests " + QString::number(m_requestQueue.size()));
    return true;
}




void BackendRestConnection::requestError(QNetworkReply::NetworkError error)
{
    switch(error)
    {
    case QNetworkReply::NoError:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: NoError";
        emit rawOutput("Request error: NoError");
        break;

    case QNetworkReply::ConnectionRefusedError:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ConnectionRefusedError";
        emit rawOutput("Request error: ConnectionRefusedError");
        break;
    case QNetworkReply::RemoteHostClosedError:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: RemoteHostClosedError";
        emit rawOutput("Request error: RemoteHostClosedError");
        break;
    case QNetworkReply::HostNotFoundError:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: HostNotFoundError";
        emit rawOutput("Request error: HostNotFoundError");
        break;
    case QNetworkReply::TimeoutError:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: TimeoutError";
        emit rawOutput("Request error: TimeoutError");
        break;
    case QNetworkReply::OperationCanceledError:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: OperationCanceledError";
        emit rawOutput("Request error: OperationCanceledError");
        break;
    case QNetworkReply::SslHandshakeFailedError:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: SslHandshakeFailedError";
        emit rawOutput("Request error: SslHandshakeFailedError");
        break;
#if QT_VERSION >= 0x040700
    case QNetworkReply::TemporaryNetworkFailureError:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: TemporaryNetworkFailureError";
        emit rawOutput("Request error: TemporaryNetworkFailureError");
        break;
#endif
    case QNetworkReply::UnknownNetworkError:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: UnknownNetworkError";
        emit rawOutput("Request error: UnknownNetworkError");
        break;

    // proxy errors (101-199):
    case QNetworkReply::ProxyConnectionRefusedError:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProxyConnectionRefusedError";
        emit rawOutput("Request error: ProxyConnectionRefusedError");
        break;
    case QNetworkReply::ProxyConnectionClosedError:
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProxyConnectionClosedError";
        emit rawOutput("Request error: ProxyConnectionClosedError");
        break;
    case QNetworkReply::ProxyNotFoundError:
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProxyNotFoundError";
        emit rawOutput("Request error: ProxyNotFoundError");
        break;
    case QNetworkReply::ProxyTimeoutError:
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProxyTimeoutError";
        emit rawOutput("Request error: ProxyTimeoutError");
        break;
    case QNetworkReply::ProxyAuthenticationRequiredError:
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProxyAuthenticationRequiredError";
        emit rawOutput("Request error: ProxyAuthenticationRequiredError");
        break;
    case QNetworkReply::UnknownProxyError:
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: UnknownProxyError";
        emit rawOutput("Request error: UnknownProxyError");
        break;

    // content errors (201-299):
    case QNetworkReply::ContentAccessDenied:
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ContentAccessDenied";
        emit rawOutput("Request error: ContentAccessDenied");
        break;
    case QNetworkReply::ContentOperationNotPermittedError:
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ContentOperationNotPermittedError";
        emit rawOutput("Request error: ContentOperationNotPermittedError");
        break;
    case QNetworkReply::ContentNotFoundError:
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ContentNotFoundError";
        emit rawOutput("Request error: ContentNotFoundError");
        break;
    case QNetworkReply::AuthenticationRequiredError:
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: AuthenticationRequiredError";
        emit rawOutput("Request error: AuthenticationRequiredError");
        break;
    case QNetworkReply::ContentReSendError:
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ContentReSendError";
        emit rawOutput("Request error: ContentReSendError");
        break;
    case QNetworkReply::UnknownContentError:
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: UnknownContentError";
        emit rawOutput("Request error: UnknownContentError");
        break;

    // protocol errors
    case QNetworkReply::ProtocolUnknownError:
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProtocolUnknownError";
        emit rawOutput("Request error: ProtocolUnknownError");
        break;
    case QNetworkReply::ProtocolInvalidOperationError:
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProtocolInvalidOperationError";
        emit rawOutput("Request error: ProtocolInvalidOperationError");
        break;
    case QNetworkReply::ProtocolFailure:
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request error: ProtocolFailure";
        emit rawOutput("Request error: ProtocolFailur");
        break;
    }
}

void BackendRestConnection::requestSslError(QList<QSslError> errorList)
{
    foreach(QSslError error, errorList)
    {
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "SSL error:" << error.errorString();
        emit rawOutput("SSL error: " + error.errorString());
    }
}


bool BackendRestConnection::unCompressResponse(QByteArray &data)
{
//    QByteArray temp = data;
    //qDebug() << data;
    /// Remove XML header&footer
    data = data.replace("<base64Binary xmlns=\"http://schemas.microsoft.com/2003/10/Serialization/\">", "");
    data = data.replace("</base64Binary>", "");
//        temp = temp.mid(74, 217 - 74 + 1);
    //qDebug() << data;
    /// Base64 decoding
    data = QByteArray::fromBase64(data);

    //qDebug() << data;

//    qDebug() << "Size header:" << qFromBigEndian<quint32>((uchar*)data.left(4).data());

//    QByteArray temp;

//    temp = qUncompress(data);

    /// zlib decompression
    data = qUncompress(data);


//    qDebug() << "data length:" << data.length();
//    qDebug() << "temp length:" << temp.length();



    //qDebug() << data;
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

//    /// Check if the errors are ignorable
//    if(errlist.count() == 3)
//    {
//        foreach(QSslError error, errlist)
//        {
//            if(error.error() != QSslError::UnableToGetLocalIssuerCertificate &&
//               error.error() != QSslError::UnableToVerifyFirstCertificate    &&
//               error.error() != QSslError::HostNameMismatch)
//            {
//                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Unignorable ssl error found in list, don't call ignoreSslErrors";
//                return;    /// Unignorable ssl error found in list, don't call ignoreSslErrors
//            }
//        }
        reply->ignoreSslErrors(errlist);
//    }
        //    else qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Unignorable ssl error found in list, don't call ignoreSslErrors";
}

bool BackendRestConnection::startNextRequest()
{
    /// Check if there are any requests in the queue
    if(m_requestQueue.isEmpty())
    {
        /// Check for running requests
        if(m_runningRequestsList.isEmpty())
        {
            /// Check when the last request was sent
            if(m_lastRequestSent.addSecs(m_minAllowedRequestInterval) < QDateTime::currentDateTimeUtc())
            {
                /// @todo Add the Controller's current status in the details field of the event
                postApEvent(Client::ErrorEvent, "Error situation in AP. No requests sent in " + QString::number(m_minAllowedRequestInterval)
                            + " seconds", "");
            }
        }
        emit status(m_requestQueue, m_runningRequestsList);
        return false;
    }
    QNetworkRequest netreq;
    /// Check if we can make a new request
    if(newRequest(netreq, m_requestQueue.first()->url(), m_requestQueue.first()->bypassRequestCountCheck()))
    {
        QNetworkReply *reply;
        /// Get the first RestRequest object pointer from the queue
        RestRequest *request = m_requestQueue.dequeue();
        /// Check if we have tried this request too many times
        /// @todo Should we do this check in the response handlers?
        if(request->requestCount() > m_maxRequestTries)
        {
            if(request->type() == DeleteAPAction)   ///< Assume that the Action has been deleted and inform the Core
            {
                emit response(request->type(), request->metaData());    ///< metaData (should) contain the value that was deleted (ActionID)
            }

            delete request;
            return startNextRequest(); ///< OOOH, Recursion!
        }
        /// Create and initialize a timer object
        QTimer *timer = new QTimer;
        timer->setInterval(m_restRequestTimeout);
        timer->setSingleShot(true);
        /// Attach the timer to the RestRequest object
        request->attachTimer(timer);
        QByteArray data;
#ifdef HTTP_REQUEST_COMPRESS
        bool compressed = false;
        data = request->compressedData(&compressed);
        /// Check if the request data is compressed and set appropriate header if it is
        if(compressed)
        {
            netreq.setRawHeader("Content-Encoding", "deflate");
        }
#else
        data = request->data();
#endif
        switch(request->operation())
        {
        case QNetworkAccessManager::GetOperation:
            //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "URL:" << request->url().toString() << "GET started";
            emit rawOutput(request->url().toString() + " GET started");
            reply = m_network->get(netreq);
            QObject::connect(reply, SIGNAL(finished()), this, SLOT(getRequestFinished()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64,qint64)));
            break;

        case QNetworkAccessManager::PutOperation:
            //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "URL:" << request->url().toString() << "PUT started";
            emit rawOutput(request->url().toString() + " PUT started");
            reply = m_network->put(netreq, data);
            QObject::connect(reply, SIGNAL(finished()), this, SLOT(putRequestFinished()));
            QObject::connect(reply, SIGNAL(uploadProgress(qint64,qint64)), request, SLOT(uploadProgress(qint64,qint64)));
            break;

        case QNetworkAccessManager::PostOperation:
            //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "URL:" << request->url().toString() << "POST started";
            emit rawOutput(request->url().toString() + " POST started");
            reply = m_network->post(netreq, data);
            QObject::connect(reply, SIGNAL(finished()), this, SLOT(postRequestFinished()));
            QObject::connect(reply, SIGNAL(uploadProgress(qint64,qint64)), request, SLOT(uploadProgress(qint64,qint64)));
            break;

        case QNetworkAccessManager::DeleteOperation:
            //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "URL:" << request->url().toString() << "DELETE started";
            emit rawOutput(request->url().toString() + " DELETE started");
            reply = m_network->deleteResource(netreq);
            QObject::connect(reply, SIGNAL(finished()), this, SLOT(deleteRequestFinished()));
            QObject::connect(reply, SIGNAL(downloadProgress(qint64,qint64)), request, SLOT(downloadProgress(qint64,qint64)));
            break;

        default:
            /// Unknown/unsupported request operation, delete it and return
            //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Unknown/unsupported request operation, deleting request";
            emit rawOutput("Unknown/unsupported request operation, deleting request");
            delete request;
            return false;
        }
        /// Update last request sent time
        m_lastRequestSent   = QDateTime::currentDateTimeUtc();
        /// Attach the QNetworkReply object to the RestRequest object and increment request counter
        request->attachQNetworkReply(reply);
        request->incrementRequestCount();
        /// Connect finished signal to timer slot and start the timer
        QObject::connect(reply, SIGNAL(finished()), timer, SLOT(stop()));
        request->startTimer();
        /// Insert request to the m_runningRequestsList
        m_runningRequestsList.append(request);
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Running requests" << m_runningRequestsList.size();
        emit rawOutput("Running requests " + QString::number(m_runningRequestsList.size()));
        emit status(m_requestQueue, m_runningRequestsList);
        return true;
    }
    else
    {
        emit status(m_requestQueue, m_runningRequestsList);
        return false;
    }
}


void BackendRestConnection::loadRequestsFromDisk()
{
    /// What do we do if this fails?
    if(m_requestCache.isOpen() || m_requestCache.open(QIODevice::ReadWrite))
    {
        m_requestCache.seek(0);
        QJson::Parser parser;
        bool ok = false;
        QByteArray data = m_requestCache.readAll().trimmed();
        /// Remove last ',' and add missing '[' & ']' to make the data into proper json
        if(data.endsWith(','))
        {
            data.chop(1);
            data.prepend('[');
            data.append(']');
        }
        QVariantList requestCache = parser.parse(data, &ok).toList();

        while(!requestCache.isEmpty() && m_requestQueue.size() < m_maxPendingBackendRequests)
        {
            QVariant var = requestCache.takeFirst();
            RestRequest *request = new RestRequest(var.toMap());
            QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
            m_requestQueue.enqueue(request);
        }

        /// Clear file
        m_requestCache.resize(0);
        /// If all requests didn't fit in the queue, write the rest back to the file
        if(!requestCache.isEmpty())
        {
            /// Serialize the QVariantList back to a QByteArray
            QJson::Serializer serializer;
            data = serializer.serialize(requestCache).trimmed();
            /// Remove the '[' & ']' and add a ',' to make it easier to append data to the file later
            data = data.mid(1, data.size() - 2).trimmed();
            data.append(',');
            m_requestCache.write(data);
        }
    }
}

void BackendRestConnection::saveAllRequestsToDisk()
{
    /// Save the running & pending requests to the front of the file and the cache list to the end
    if(m_requestCache.isOpen() || m_requestCache.open(QIODevice::ReadWrite))
    {
        m_requestCache.seek(0);
        /// Read the existing data from the file
        QByteArray data = m_requestCache.readAll().trimmed();
        QByteArray temp;
        QJson::Serializer serializer;
        QVariantList requests;
        RestRequest *request;
        /// Serialize running & pending requests
        while(!m_runningRequestsList.isEmpty())
        {
            request = m_runningRequestsList.takeFirst();
            requests.append(request->toMap());
            delete request;
        }
        while(!m_requestQueue.isEmpty())
        {
            request = m_requestQueue.takeFirst();
            requests.append(request->toMap());
            delete request;
        }
        /// Prepend serialized data to the bytearray
        if(!requests.isEmpty())
        {
            /// Remove the '[' & ']' and add a ','
            temp = serializer.serialize(requests).trimmed();
            temp = temp.mid(1, temp.size() - 2).trimmed();
            temp.append(',');
            data.prepend(temp);
            requests.clear();
            temp.clear();
        }

        /// Now we serialize the requests from the cache list
        while(!m_requestCacheList.isEmpty())
        {
            request = m_requestCacheList.takeFirst();
            requests.append(request->toMap());
            delete request;
        }

        /// Append serialized data to the bytearray
        if(!requests.isEmpty())
        {
            /// Remove the '[' & ']' and add a ','
            temp = serializer.serialize(requests).trimmed();
            temp = temp.mid(1, temp.size() - 2).trimmed();
            temp.append(',');
            data.append(temp);
        }

        /// Write all serialized data back to file
        m_requestCache.resize(0);
        m_requestCache.write(data);
        m_requestCache.flush();
    }
}

void BackendRestConnection::saveCacheListToDisk()
{
    if(m_requestCache.isOpen() || m_requestCache.open(QIODevice::ReadWrite))
    {
        /// Go to the end of file so we can append the new data
        m_requestCache.seek(m_requestCache.size());
        /// @debug Debug printing
        if(m_requestCache.atEnd())
        {
            emit rawOutput("DEBUG: saveCacheListToDisk atEnd == true");
        }
        /// Read the existing data from the file
        QByteArray data;
        QJson::Serializer serializer;
        QVariantList requests;
        RestRequest *request;

        while(!m_requestCacheList.isEmpty())
        {
            request = m_requestCacheList.takeFirst();
            requests.append(request->toMap());
            delete request;
        }

        if(!requests.isEmpty())
        {
            /// Remove the '[' & ']' and add a ','
            data = serializer.serialize(requests).trimmed();
            data = data.mid(1, data.size() - 2).trimmed();
            data.append(',');
            /// Write all serialized data to file
            m_requestCache.resize(0);
            m_requestCache.write(data);
            m_requestCache.flush();
        }
    }
}

void BackendRestConnection::enqueueRequest(RestRequest *request)
{
    /// Try to combine requests if the type is PostRtls
    if(request->type() == BackendRestConnection::PostRtls)
    {
        /// Check if there is a pending Rtls Request that we could add the new data to
        foreach (RestRequest *req, m_requestQueue)
        {
            if(req->type() == BackendRestConnection::PostRtls)
            {
                //dataList = req->rawData().toMap().value("RtlsMessages").toList();
                /// Check if there is room for more data in the request
                /// @todo check the data size instead of the list length
                if(req->rawData().toMap().value("RtlsMessages").toList().length() < 6)
                {
                    req->rawData().toMap().value("RtlsMessages").toList().append(request->rawData().toMap().value("RtlsMessages").toList().first());
                    /// Delete unnecessary request object
                    delete request;
                    return;
                }
            }
        }
    }
    /// Could not find requests that we could append the new data or request not PostRtls, check if the queue is full
    if(m_requestQueue.size() < m_maxPendingBackendRequests)
    {
        /// Queue was not full, append new request and exit
        m_requestQueue.enqueue(request);
        return;
    }
    else
    {
        /// Queue was full, insert data into cache list if possible
        /// Try to combine requests if the type is PostRtls
        if(request->type() == BackendRestConnection::PostRtls)
        {
            /// Check if there is a Rtls Request that we could add the new data to
            foreach (RestRequest *req, m_requestCacheList)
            {
                if(req->type() == BackendRestConnection::PostRtls)
                {
                    /// Check if there is room for more data in the request
                    /// @todo check the data size instead of the list length
                    if(req->rawData().toMap().value("RtlsMessages").toList().length() < 6)
                    {
                        req->rawData().toMap().value("RtlsMessages").toList().append(request->rawData().toMap().value("RtlsMessages").toList().first());
                        /// Delete unnecessary request object
                        delete request;
                        return;
                    }
                }
            }
        }
        /// Could not find requests that we could append the new data or request not PostRtls, check if the list is full
        if(m_requestCacheList.size() >= 10)
        {
            /// Queue was full, write it to disk
            saveCacheListToDisk();
            m_requestCacheList.enqueue(request);
        }
    }
}


