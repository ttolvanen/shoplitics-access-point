#include "backendrestconnection.h"

BackendRESTConnection::BackendRESTConnection(QString server, QThread *backendThread, QObject *parent) :
    QObject(parent)
{
    this->moveToThread(backendThread);
    m_network = new QNetworkAccessManager();
    m_network->moveToThread(backendThread);
    m_network->setParent(this);
    m_serverAddress = server;
    QObject::connect(m_network, SIGNAL(finished(QNetworkReply *)), SLOT(requestFinished(QNetworkReply *)));
    QObject::connect(m_network, SIGNAL(authenticationRequired(QNetworkReply *, QAuthenticator *)),
                     SLOT(authenticationRequiredError(QNetworkReply *, QAuthenticator *)));
}

void BackendRESTConnection::requestFinished(QNetworkReply *reply)
{
    QJson::Parser jsonParser;
    bool ok;

//    QNetworkRequest request = reply->request();

//    QString url = reply->request().url().toString();
    int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();


    /// Check error
    if(reply->error() > 0)
    {
        qDebug() << "Error" << reply->errorString();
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
                        emit newActionListJSON(response);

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
                    break;
                }
            }
            else
            {
                qDebug() << "GET operation failed. Errorcode:" << status;
            }
        break;

        case QNetworkAccessManager::PutOperation:
//            if(status >= 200 && status <= 226)  //Success
//            {
//                if(url.contains(QRegExp("/REST/tag/\\d+$")))  //Tag data was updated
//                {

//                }
//                else if(url.contains(QRegExp("/REST/tag/\\d+/action/\\d+$")) ||
//                        url.contains(QRegExp("/REST/action/\\d+$")))    //Done-value of action was updated
//                {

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

}

void BackendRESTConnection::putAP(quint64 apID)
{
    QNetworkRequest request;
    request.setUrl(QUrl(m_serverAddress + "AP"));
    QNetworkReply *reply;

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QByteArray json = ("{ \"AP\" : " + QString::number(apID) + "}").toAscii();

    reply = m_network->put(request, json);
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutAPSettings));
}

void BackendRESTConnection::putAPSettings(quint64 apID, const QByteArray &settings)
{
    QNetworkRequest request;
    request.setUrl(QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/Settings"));
    QNetworkReply *reply;

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    reply = m_network->put(request, settings);
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutAPSettings));
}

void BackendRESTConnection::getAPSettings(quint64 apID)
{
    QNetworkRequest request;
    request.setUrl(QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/Settings"));
    QNetworkReply *reply;

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    reply = m_network->get(request);
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetAPSettings));
}

void BackendRESTConnection::getAPActionQueue(quint64 apID)
{
    QNetworkRequest request;
    request.setUrl(QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/ActionQueue"));
    QNetworkReply *reply;

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    reply = m_network->get(request);
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetAPActionQueue));
}

void BackendRESTConnection::deleteAPAction(quint64 apID, QString actionID)
{
    QNetworkRequest request;
    request.setUrl(QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/ActionQueue/" + actionID));
    QNetworkReply *reply;

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    reply = m_network->deleteResource(request);
    /// Set request type, AP ID & Action ID to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::DeleteAPAction));
//    reply->setProperty("APID", QVariant(apID));
    reply->setProperty("ActionID", QVariant(actionID));
}

void BackendRESTConnection::deleteAPActionQueue(quint64 apID)
{
    QNetworkRequest request;
    request.setUrl(QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/ActionQueue"));
    QNetworkReply *reply;

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    reply = m_network->deleteResource(request);
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::DeleteAPActionQueue));
}

void BackendRESTConnection::getDefaultTagParameters(quint64 apID)
{
    QNetworkRequest request;
    request.setUrl(QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/DefaultTagParameters"));
    QNetworkReply *reply;

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    reply = m_network->get(request);
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetDefaultTagParameters));
}

void BackendRESTConnection::putAPAlert(quint64 apID/* alert */)
{
    QNetworkRequest request;
    request.setUrl(QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/Alert"));
    QNetworkReply *reply;

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QByteArray json = "{ \"Alert\" : \"0\"}";

    reply = m_network->put(request, json);
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutAPAlert));
}

void BackendRESTConnection::getAPMeta(quint64 apID)
{
    QNetworkRequest request;
    request.setUrl(QUrl(m_serverAddress + "AP/" + QString::number(apID) + "/Meta"));
    QNetworkReply *reply;

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    reply = m_network->get(request);
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetAPMeta));
}

void BackendRESTConnection::putTagVoltage(quint64 tagID, quint8 voltage)
{
    QNetworkRequest request;
    request.setUrl(QUrl(m_serverAddress + "Tag/" + QString::number(tagID) + "/Voltage"));
    QNetworkReply *reply;

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QByteArray json = ("{ \"Voltage\" : " + QString::number(voltage) + "}").toAscii();

    reply = m_network->put(request, json);
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutTagVoltage));
}

void BackendRESTConnection::putTagRSSIValue(quint64 tagID, quint8 rssi)
{
    QNetworkRequest request;
    request.setUrl(QUrl(m_serverAddress + "Tag/" + QString::number(tagID) + "/RSSIValues"));
    QNetworkReply *reply;

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QByteArray json = ("{ \"RSSIValue\" : " + QString::number(rssi) + "}").toAscii();

    reply = m_network->put(request, json);
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::PutTagRSSIValue));
}

void BackendRESTConnection::getTagLocation(quint64 tagID)
{
    QNetworkRequest request;
    request.setUrl(QUrl(m_serverAddress + "Tag/" + QString::number(tagID) + "/Location"));
    QNetworkReply *reply;

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    reply = m_network->get(request);
    /// Set request type to make response parsing easier
    reply->setProperty("RequestType", QVariant(BackendRESTConnection::GetTagLocation));
}

//void BackendRESTConnection::putActionDone(quint16 tagid, quint32 actionid)
//{
//    QNetworkRequest request;

//    request.setUrl(QUrl(m_serverAddress + "tag/" + QString::number(tagid) + "/action/" + QString::number(actionid)));
//    QNetworkReply *reply;

//    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

//    reply = m_network->put(request, "{ \"done\" : \"1\" }");
//}


//void BackendRESTConnection::getImage(quint16 imageid)
//{
//    QNetworkRequest request;
//    request.setUrl(QUrl(m_serverAddress + "image/" + QString::number(imageid)));
//    QNetworkReply *reply;

//    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

//    reply = m_network->get(request);
//}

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
