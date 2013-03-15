#include "rtlscore.h"

RtlsCore::RtlsCore(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                    BackendRestConnection *backend, QString apID, QObject *parent) :
     ControllerCore(comm, endpoint, client, server, disp, backend, apID, parent)
{

}

RtlsCore::RtlsCore(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                 BackendRestConnection *backend, const QVariantMap &data, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, data.value("RtlsCore").toMap(), parent)
{

}

void RtlsCore::backendResponseHandler(BackendRestConnection::RestRequestType requestType, QVariant responseData)
{
    /// Check the request type and handle the response accordingly
    switch(requestType)
    {
    case BackendRestConnection::PutGPSFix:
    case BackendRestConnection::PostRtls:
        /// Do nothing
        break;

    default:
        /// Call base class method
        ControllerCore::backendResponseHandler(requestType, responseData);
        break;
    }
}

void RtlsCore::newActions(const QVariant &actionsJSON)
{
    foreach(QVariant var, actionsJSON.toList())
    {
        /** @todo There is something funky in the JSON.
          * There is an "extra level" in the array that we receive so we have to jump through hoops a bit here to get the actual QVariant that we want
          * Figure out with Shahin how to fix this in the backend if possible.
          * @note No need to fix the JSON, the data format will be changed to BSON in the future and it will have a much better parser class(es) and everything */
        QVariant a = var.toMap().begin().value();

        QString targetID = a.toMap().value("TargetDeviceID").toString().toUpper();

        /// Check if target is this AP
        /// @todo Find out if AP id's are the same format as tag UID's
        /// @todo Backend: In AP Actions "TargetDeviceID" should be same as "AccessPoint"!
//        if(targetID == m_apID)
        if(a.toMap().value("AccessPoint").toString() == m_apId)
        {

            foreach (Action *apAction, m_apActions)
            {
                /// Check if we already have this action in the list
                if(a.toMap().value("ActionSerialNumber").toString() == apAction->actionID())
                {
                    /// Action was already in the list, start next loop iteration
                    continue;
                }
            }

            /// Check if this is a proper an accepted action for this type of AP and if it is then construct it
            if(a.toMap().value("ActionType").toInt() == Action::GetAPParametersActionType)
            {
                /// @todo We delete the GetAPParametersActionType right away here
                ///       until I can figure out a way to do it properly after the parameters have been loaded, with this new backend logic
                m_backend->getAp();
                m_backend->deleteAction(a.toMap().value("ActionSerialNumber").toString());
            }
            else if(a.toMap().value("ActionType").toInt() == Action::APFirmwareActionType)
            {
                Action *action = new APFirmwareAction(a.toMap());
                /// Set interface objects, (only DASH7Client & DASH7Server needed)
                action->setInterfaceObjects(NULL, m_client, NULL, NULL, m_server);
                /// Connect signals
                QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(apActionDone(QString,bool)));
                QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(apActionFailed(QString,bool,QString,QString)));
                QObject::connect(action, SIGNAL(saveAndReboot()), this, SLOT(shutDown()));
                m_apActions.append(action);
            }
            else if(a.toMap().value("ActionType").toInt() == Action::ISFBActionType)
            {
                Action *action = new ISFBAction(a.toMap());
                action->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display, m_server);
                QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(apActionDone(QString,bool)));
                QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(apActionFailed(QString,bool,QString,QString)));
                m_apActions.append(action);
            }
            else
            {
                /// ERROR
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown or unsupported Content Action received from backend. Ignoring";
                continue;
            }

            /// Update m_latestActionID
            /// @todo HANDLE INT OVERFLOW!
            if(a.toMap().value("ActionSerialNumber").toString().toULongLong() >= m_latestActionID + 1)
            {
                m_latestActionID = a.toMap().value("ActionSerialNumber").toString().toULongLong();
            }
        }
        else
        {
            /// No tag specific actions for this Controller type!
        }
    }
    /// Call action handler(?)
    this->actionHandler();
}


void RtlsCore::saveControllerData() const
{
    QVariantMap data;
    data.insert("BackendRESTConnection", m_backend->toMap());
    data.insert("RtlsCore", this->toMap());
    QJson::Serializer ser;

    QFile file("controllerconf");
    if(!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to open controllerconf-file to save program data";
        return;
    }

    file.write(ser.serialize(data));
    file.close();
}

QVariantMap RtlsCore::toMap() const
{
    QVariantMap map = ControllerCore::toMap();

    return map;
}


void RtlsCore::messageHandler(const MPipeMessage &receivedMsg)
{
    /// Call base class handler first
    ControllerCore::messageHandler(receivedMsg);

    /// Check if this was an announcement of file message
    if(receivedMsg.directiveId() == ALP::DirID_Response && receivedMsg.directiveCmd() == ALP::DirCMD_AnnouncementOfFile)
    {
        const MPipe_AnnouncementOfFile *aof = static_cast<const MPipe_AnnouncementOfFile *>(&receivedMsg);
        /// Get sender id
        QString senderId = aof->getSenderId();
        qint8 aofRssi  = aof->getRSSI();
        /// Get AoF data
        QByteArray aofData;
        quint8     fileId;
        quint8     offset;
        if(!aof->getPayloadData(fileId, offset, aofData))
        {
            /// Failed to extract AoF data from message (erroneous message?). Ignore message
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Erroneous Announcement of file message received from ID:" << senderId << "Ignoring";
            return;
        }
        /// Check the file ID
        if(fileId == 0xC2)
        {
            if(aofData.length() < 2)
            {
                /// Not enough data in the aof message
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Not enough data in the Beacon collection aof message received from beacon VID:" << senderId << "Ignoring";
                return;
            }
            /// Parse the beacon data from the message
            quint8 beaconVoltage = quint8(aofData.at(0));
            quint8 flags         = quint8(aofData.at(1));

//            /// Remove parsed bytes from the array to make the parsing of the tag data a bit easier
//            aofData = aofData.right(aofData.length() - 2);

            /// Parse the (possible) tag data from the message
            int tagRowCount = (aofData.length() - 2) / 5;

            parseRssiList(aofData.data() + 2, tagRowCount);
        }
    }
}

bool RtlsCore::parseRssiList(const char* data, int rowCount)
{
    for(int i = 0; i < rowCount; i++)
    {
        QString tagVid    = QByteArray(data + (i * 5), 2).toHex().toUpper();
        while(tagVid.size() < 4) tagVid.prepend('0');
        qint8 tagToBRssi  = data[2 + (i * 5)];
        qint8 apToTagRssi = data[3 + (i * 5)];
        quint8 tagVoltage = quint8(data[4 + (i * 5)]);
        /// @todo Add parsed data to temporary list, or return it as a return variable (QVariantList?)
    }
}

bool RtlsCore::setParameters(const QVariantMap &parameters)
{
    bool settingsChanged = ControllerCore::setParameters(parameters);

    if(parameters.contains("RtlsParameters"))
    {
//        QVariantMap rtlsParams = parameters.value("RtlsParameters").toMap();
    }

    if(settingsChanged)
    {
        m_backupTimer->start(); /// Restart timer
        this->saveControllerData();
    }

    return settingsChanged;
}


