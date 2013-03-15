#include "rtlscore.h"

RtlsCore::RtlsCore(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                    BackendRestConnection *backend, QString apID, QObject *parent) :
     ControllerCore(comm, endpoint, client, server, disp, backend, apID, parent)
{
    /// Try to read the ISFB file 0xD0
    m_server->readFromISF(0xD0, 0, 0, m_d0Data);
}

RtlsCore::RtlsCore(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                 BackendRestConnection *backend, const QVariantMap &data, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, data.value("RtlsCore").toMap(), parent)
{
    QVariantMap coreData = data.value("SC1_Core").toMap();
    if(coreData.contains("D0Data"))
    {
        m_d0Data = coreData.value("D0Data").toByteArray();
    }
    else
    {
        /// Try to read data from the gateway itself
        m_server->readFromISF(0xD0, 0, 0, m_d0Data);
    }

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

                /// If this was a write ISFB 0xD0 Action, then we need to store the data
                if(a.toMap().value("FileId").toInt() == 0xD0)
                {
                    m_d0Data.clear();
                    foreach (QVariant var, a.toMap().value("Payload").toList())
                    {
                        m_d0Data.append(var.toUInt());
                    }
                }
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

void RtlsCore::actionHandler()
{
    /// Check if there is already a running Action
    if(m_pendingAction == NULL)
    {
        foreach (Action *a, m_apActions)
        {
            /// Get the next undone action
            if(!a->isDone())
            {
                /// If the Action is a FirmwareAction we need to stop the D7CommStateMachine watchdog and read the file 0xD0 (if needed) so we can rewrite it after the reprogramming
                if(a->type() == Action::APFirmwareActionType)
                {
                    if(((APFirmwareAction*)a)->firmwareType() == "Cc430")
                    {
                        /// @todo Stop watchdog (first actually implement the watchdog!)
                        ISFBAction *action;
                        int i = 0;
                        /// Check if there is stored data, if not then try to read the current data
                        if(m_d0Data.isEmpty())
                        {
                            while(!m_server->readFromISF(0xD0, 0, 0, m_d0Data) && ++i < 5)
                            {
    //                            Client::SleeperThread
                            }
                        }
                        /// Check if we have ok data for the 0xD0 file
                        /// @note The file size is subject to change!
                        if(i < 5 && m_d0Data.size() == 15)
                        {
                            action = new ISFBAction(true, m_apId, "-1", m_apId, 0xD0, m_d0Data, 1);
                            action->setInterfaceObjects(m_comm, m_client, m_endpoint, m_display, m_server);
                            QObject::connect(action, SIGNAL(actionDone(QString,bool)), this, SLOT(apActionDone(QString,bool)));
                            QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(apActionFailed(QString,bool,QString,QString)));

                            m_apActions.append(action);
                        }
                        else
                        {
                            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "DEBUG: Failed to read ISFB file 0xD0";
                        }
                    }
                }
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

    if(!m_d0Data.isEmpty())
    {
        map.insert("D0Data", m_d0Data);
    }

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

            if(tagRowCount)
            {
                QVariantList list = parseRssiList(aofData.data() + 2, tagRowCount);
            }
        }
    }
    /// Check if this was an announcement of file message
    else if(receivedMsg.directiveId() == ALP::DirID_Agaidi && receivedMsg.directiveCmd() == ALP::DirCMD_LogISF)
    {
        const MPipe_Agaidi_LogISFFile *logISF = static_cast<const MPipe_Agaidi_LogISFFile *>(&receivedMsg);

        /// Check if this is the tag rssi list file
        if(logISF->isfId() == 0xC2 && logISF->offset() = 0)
        {
            QByteArray data = logISF->fileData();

            /// Parse the (possible) tag data from the message
            int tagRowCount = (data.length() /*- 2*/) / 5;

            if(tagRowCount)
            {
                QVariantList list = parseRssiList(aofData.data() /*+ 2*/, tagRowCount);
            }

            /// @todo Send gathered data to backend
        }
    }
}

QVariantList RtlsCore::parseRssiList(const char* data, int rowCount)
{
    QVariantList list;
    for(int i = 0; i < rowCount; i++)
    {
        QString tagVid    = QByteArray(data + (i * 5), 2).toHex().toUpper();
        while(tagVid.size() < 4) tagVid.prepend('0');
        qint8 tagToBRssi  = data[2 + (i * 5)];
        qint8 apToTagRssi = data[3 + (i * 5)];
        quint8 tagVoltage = quint8(data[4 + (i * 5)]);
        /// @todo Add parsed data to temporary list, or return it as a return variable (QVariantList?)
    }
    return list;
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


