#include "action.h"
#include "controller_conf.h"

Action::Action()
{
    m_done      = false;
    m_waitingForResponse   = false;
    m_local     = false;
    m_type      = InvalidType;
    m_broadcast = false;
    m_running   = false;
    m_actionTimer.setSingleShot(true);
    m_actionTimer.setInterval(ACTION_TIMEOUT);
    QObject::connect(&m_actionTimer, SIGNAL(timeout()), this, SLOT(actionTimeout()));
    m_failCounter      = 0;
    m_radioFailCounter = 0;
    m_syncTrainLength  = 2000;
    m_actionDetails    = "";
}

Action::Action(ActionType actionType)
{
    m_done      = false;
    m_waitingForResponse   = false;
    m_local     = true;
    m_type      = actionType;
    m_broadcast = true;
    m_running   = false;
    m_actionTimer.setSingleShot(true);
    m_actionTimer.setInterval(ACTION_TIMEOUT);
    QObject::connect(&m_actionTimer, SIGNAL(timeout()), this, SLOT(actionTimeout()));
    m_failCounter      = 0;
    m_radioFailCounter = 0;
    m_syncTrainLength  = 2000;
    m_actionDetails    = "";
}

Action::Action(bool local, const QString &apID, const QString &actionID, const QString &targetID, ActionType actionType)
{
    m_local     = local;
    m_apID      = apID;
    m_actionID  = actionID;
    m_targetID  = targetID;
    m_type      = actionType;
    m_done      = false;
    m_waitingForResponse   = false;
    m_broadcast = false;
    m_running   = false;
    m_actionTimer.setSingleShot(true);
    m_actionTimer.setInterval(ACTION_TIMEOUT);
    QObject::connect(&m_actionTimer, SIGNAL(timeout()), this, SLOT(actionTimeout()));
    m_failCounter      = 0;
    m_radioFailCounter = 0;
    m_syncTrainLength  = 2000;
    m_actionDetails    = "";
}

Action::Action(bool local, const QString &apID, const QString &actionID, ActionType actionType)
{
    m_local     = local;
    m_apID      = apID;
    m_actionID  = actionID;
    m_targetID  = "";
    m_type      = actionType;
    m_done      = false;
    m_waitingForResponse   = false;
    m_broadcast = true;
    m_running   = false;
    m_actionTimer.setSingleShot(true);
    m_actionTimer.setInterval(ACTION_TIMEOUT);
    QObject::connect(&m_actionTimer, SIGNAL(timeout()), this, SLOT(actionTimeout()));
    m_failCounter      = 0;
    m_radioFailCounter = 0;
    m_syncTrainLength  = 2000;
    m_actionDetails    = "";
}

Action::Action(const QMap<QString, QVariant> &action)
{
    if(action.contains("AccessPoint"))
    {
        m_apID = action.value("AccessPoint").toString();
    }
    else
    {
        m_apID = "";
    }

    if(action.contains("ActionSerialNumber"))
    {
        m_actionID = action.value("ActionSerialNumber").toString();
    }
    else
    {
        m_actionID = "";
    }

    if(action.contains("TargetDeviceID"))
    {
        m_targetID = action.value("TargetDeviceID").toString();
    }
    else
    {
        m_targetID = "";
    }

    if(action.contains("ActionType"))
    {
        m_type = (ActionType)action.value("ActionType").toInt();
    }
    else
    {
        m_type = InvalidType;
    }
    /// Check for non backend data in the map

    if(action.contains("Done"))
    {
        m_done = action.value("Done").toBool();
    }
    else
    {
        m_done = false;
    }

    if(action.contains("Local"))
    {
        m_local = action.value("Local").toBool();
    }
    else
    {
        m_local = false;
    }

    if(action.contains("State"))
    {
        m_state = action.value("State").toInt();
    }
    else
    {
        m_state = 0;
    }

    if(action.contains("Broadcast"))
    {
        m_broadcast = action.value("Broadcast").toBool();
    }
    else
    {
        m_broadcast = false;
    }

    if(action.contains("ActionDetails"))
    {
        m_actionDetails = action.value("ActionDetails").toString();
    }
    else
    {
        m_actionDetails = "";
    }

    if(action.contains("SyncTrainLength"))
    {
        m_syncTrainLength = action.value("SyncTrainLength").toUInt();
    }
    else
    {
        m_syncTrainLength = 2000;
    }

    m_waitingForResponse = false;
    m_running = false;
    m_actionTimer.setSingleShot(true);
    m_actionTimer.setInterval(ACTION_TIMEOUT);
    QObject::connect(&m_actionTimer, SIGNAL(timeout()), this, SLOT(actionTimeout()));
    m_failCounter      = 0;
    m_radioFailCounter = 0;
}


//Action::Action(const Action &action) : QObject(/*action*/)
//{
//    this->setParent(action.parent());
//    this->m_actionID = action.m_actionID;

//    this->m_actionTimer.setInterval(action.m_actionTimer.interval());
//    this->m_actionTimer.setSingleShot(action.m_actionTimer.isSingleShot());

//    this->m_apID = action.m_apID;
//    this->m_broadcast = action.m_broadcast;
//    this->m_done = action.m_done;
//    this->m_local = action.m_local;
//    this->m_waitingForResponse = action.m_waitingForResponse;
//    this->m_state = action.m_state;
//    this->m_targetID = action.m_targetID;
//    this->m_type = action.m_type;
//    this->m_failCounter = action.m_failCounter;
//    this->m_radioFailCounter = action.m_radioFailCounter;
//    this->m_syncTrainLength = action.m_syncTrainLength;
//    this->m_actionDetails = action.m_actionDetails;
//}

QVariantMap Action::toMap() const
{
    QVariantMap map;
    map.insert("AccessPoint", m_apID);
    map.insert("ActionSerialNumber", m_actionID);
    map.insert("TargetDeviceID", m_targetID);
    map.insert("ActionType", m_type);

    /// Parameters not in the Action data received from the backend
    map.insert("Done", m_done);
    map.insert("Local", m_local);
    map.insert("State", m_state);
    map.insert("ActionDetails", m_actionDetails);
    map.insert("Broadcast", m_broadcast);
    map.insert("SyncTrainLength", m_syncTrainLength);

    return map;
}

void Action::basicCommunicationError(Client::ErrorCode errorCode)
{
    m_actionTimer.stop();

//    m_comm->disconnectCallbacks(this);
//    m_comm->disconnect(this, SLOT(basicCommunicationError(int)));
//    m_comm->disconnect(this, SLOT(basicCommunicationShellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray)));
    QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)));
    QObject::disconnect(m_comm, SIGNAL(shellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray)), this, SLOT(basicCommunicationShellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray)));
    m_waitingForResponse = false;


    /// check errorCode
    if(errorCode == Client::Timeout)
    {
        /// We need to send the synctrain again if there was an error
        /// @obsolete this is now done in the incrementFailCounter method when needed
//        if(m_syncTrain) m_running = false;
//        m_currentPktNum = 0;
    }

    qDebug() << "basicCommunicationError Error code:" << errorCode;
    if(incrementRadioFailCounter())
    {
        this->run();
    }
}


ISFBAction::ISFBAction(bool local, const QString &apID, const QString &actionID, const QString &targetID, const quint8 fileId, const QByteArray &data, quint8 isfbActionType)
    : Action(local, apID, actionID, targetID, Action::ISFBActionType)
{
    m_fileId         = fileId;
//    m_writeData = data;
    m_isfbActionType = isfbActionType;
    m_data           = data;
    m_state          = 1;

    /// Check if this is a remote Action
    if(m_apID == m_targetID)
    {
        m_remote = false;
    }
    else
    {
        m_remote = true;
    }
}

ISFBAction::ISFBAction(const QString &actionID, const QString &targetID, const quint8 fileId, const QByteArray &data, quint8 isfbActionType) : Action(true, 0, actionID, targetID, Action::ISFBActionType)
{
    m_isfbActionType = isfbActionType;
    m_fileId         = fileId;
    m_data           = data;
    m_state          = 1;

    /// Check if this is a remote Action
    if(m_apID == m_targetID)
    {
        m_remote = false;
    }
    else
    {
        m_remote = true;
    }
}

ISFBAction::ISFBAction(bool local, const QString &apID, const QString &actionID, const quint8 fileId, const QByteArray &data, quint8 isfbActionType)
    : Action(local, apID, actionID, Action::ISFBActionType)
{
    m_isfbActionType = isfbActionType;
    m_fileId         = fileId;
    m_data           = data;
    m_state          = 1;

    /// Check if this is a remote Action
    if(m_apID == m_targetID)
    {
        m_remote = false;
    }
    else
    {
        m_remote = true;
    }
}

ISFBAction::ISFBAction(const QMap<QString, QVariant> &action) : Action(action)
{
    m_isfbActionType = action.value("ReadWrite").toInt();

    m_data = QByteArray::fromBase64(action.value("Payload").toString().toAscii());
//    foreach (QVariant var, action.value("Payload").toList())
//    {
//        m_data.append(var.toUInt());
//    }

    m_fileId = action.value("FileId").toUInt();

    /// Check if this is a remote Action
    if(m_apID == m_targetID)
    {
        m_remote = false;
    }
    else
    {
        m_remote = true;
    }

    if(!action.contains("State"))
    {
        m_state = 1;
    }
}

QVariantMap ISFBAction::toMap() const
{
    QVariantMap map = Action::toMap();
    map.insert("ReadWrite", m_isfbActionType);
//    map.insert("FileId",m_data.begin().key());
    map.insert("FileId", m_fileId);
//    QVariantList tempList;
//    for(int i = 0; i < m_data.count(); i++)
//    {
//        tempList.append((uint)(m_data.data()[i]));
//    }

    map.insert("Payload", m_data.toBase64());
    return map;
}

void ISFBAction::basicCommunicationWriteResult(qulonglong tagID, uchar rssi, uchar fileId, int errorValue)
{
    Q_UNUSED(rssi);
    m_actionTimer.stop();
    /// @todo Do something with the RSSI value
    QObject::disconnect(m_comm, SIGNAL(writeResult(qulonglong,uchar,uchar,int)), this, SLOT(basicCommunicationWriteResult(qulonglong,uchar,uchar,int)));
    QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)));
    m_waitingForResponse = false;
    resetRadioFailCounter();
//    if(tagID == m_targetID.toULongLong(NULL, 16) && fileId == m_data.begin().key())
    if(tagID == m_targetID.toULongLong(NULL, 16) && fileId == m_fileId)
    {
        if((ALP::FileError)errorValue == ALP::FileError_NoError)
        {
            /// Write OK, change state
            this->stateDone();
//            /// Remove the data we just wrote
//            m_data.take(m_data.begin().key());
//            /// If there is no more data to write we are done
//            if(m_data.isEmpty())
//            {
//                this->stateDone();
//            }
//            else
//            {
//                /// There are still more data to write
//                this->run();
//            }
        }
        else
        {
            if(incrementFailCounter("Failed to write data to tag" + QString::number(tagID, 16) + " file 0x" + QString::number(fileId, 16)))
            {
                /// Try again
                this->run();
            }
        }
    }
    else
    {
        /// Wrong tag or file!
    }
}

void ISFBAction::basicCommunicationReadResult(qulonglong tagID, uchar rssi, uchar fileId, uchar offset, const QByteArray &data)
{
    Q_UNUSED(offset);
    m_actionTimer.stop();
//    m_comm->disconnectCallbacks(this);
    QObject::disconnect(m_comm, SIGNAL(readResult(qulonglong,uchar,uchar,uchar,QByteArray)), this, SLOT(basicCommunicationReadResult(qulonglong,uchar,uchar,uchar,QByteArray)));
    QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)));
    resetRadioFailCounter();
    /// Check tagID
    if(QString::number(tagID, 16).toUpper() == m_targetID && fileId == m_fileId)
    {
        /// Check if we read the Voltage ISFB, we report it to a different REST endpoint than the rest of the files
        /// @todo Should we have a separate Action for this with it's own basicCommunicationReadResult callback? We might need to upload this file through the normal endpoint in some case?
        /// @todo This is case specific functionality and should definetly be moved elsewhere
        if(fileId == 0x20)  /// @todo Put all these different file ID's in an enum somewhere (steal the enum from the embedded code?)
        {
            /// Extract raw voltage data from read data
            qint16 voltageRaw = (quint8)data.data()[1];

            /// @test Print out the RSSI value
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tag" << " RSSI:" << (qint8)rssi;

            /// Send status data to backend
            emit uploadRawStatus((qint8)rssi, voltageRaw);
        }
        else
        {
            /// Send RSSI data to backend
            emit uploadRSSI((qint8)rssi);
            /// Send read data to backend
            emit readResult(fileId, data);
        }
        m_waitingForResponse = false;
        m_running = false;

        /// @todo How do we know that the read was successful?
        this->stateDone();

//        /// @todo Check if the read was successful somehow before removing the file ID from the QMap
//        /// Remove read fileID from m_data QMap
//        m_data.remove(fileID);
//        /// Check if there are more files to be read in m_data, if not decrement m_state
//        if(m_data.isEmpty()) m_state--;
//        this->run();
    }
    else
    {
        /// Wrong tag or file!
    }
}

void ISFBAction::run()
{
    if(m_waitingForResponse) return;
    switch(m_state)
    {
        case 1:
        /// @todo Should non-remote ISFB actions be made as their own separate Actions?
        if(m_remote)
        {
//            m_comm->connectCallbacks(this);
            m_comm->setFrameControlFlags(0x00);
            m_comm->setFrameControlFlagMask(0x00);
//            m_comm->setClientResponseTimeout(100);
            /// @todo check m_broadcast!
            /// Check if we need to send a synctrain
            if(m_syncTrain && !m_running)
            {
                m_comm->setClientResponseTimeout(m_syncTrainLength + 1000);
                if(m_isfbActionType == 1)
                {
                    QObject::connect(m_comm, SIGNAL(writeResult(qulonglong,uchar,uchar,int)), this, SLOT(basicCommunicationWriteResult(qulonglong,uchar,uchar,int)), Qt::UniqueConnection);
                    QObject::connect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)), Qt::UniqueConnection);
                    m_comm->write(m_targetID.toULongLong(NULL, 16), m_fileId, ALP::ISFB, 0, m_data, true);
                }
                else
                {
                    QObject::connect(m_comm, SIGNAL(readResult(qulonglong,uchar,uchar,uchar,QByteArray)), this, SLOT(basicCommunicationReadResult(qulonglong,uchar,uchar,uchar,QByteArray)), Qt::UniqueConnection);
                    QObject::connect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)), Qt::UniqueConnection);
                    m_comm->read(m_targetID.toULongLong(NULL, 16), m_fileId, ALP::ISFB, 0, 0xFF, 0x01, ALP::ISFB, 0, true);
                }
            }
            else
            {
                m_comm->setClientResponseTimeout(100);
                if(m_isfbActionType == 1)
                {
                    QObject::connect(m_comm, SIGNAL(writeResult(qulonglong,uchar,uchar,int)), this, SLOT(basicCommunicationWriteResult(qulonglong,uchar,uchar,int)), Qt::UniqueConnection);
                    QObject::connect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)), Qt::UniqueConnection);
                    m_comm->write(m_targetID.toULongLong(NULL, 16), m_fileId, ALP::ISFB, 0, m_data, false);
                }
                else
                {
                    QObject::connect(m_comm, SIGNAL(readResult(qulonglong,uchar,uchar,uchar,QByteArray)), this, SLOT(basicCommunicationReadResult(qulonglong,uchar,uchar,uchar,QByteArray)), Qt::UniqueConnection);
                    QObject::connect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)), Qt::UniqueConnection);
                    m_comm->read(m_targetID.toULongLong(NULL, 16), m_fileId, ALP::ISFB, 0, 0xFF, 0x01, ALP::ISFB, 0, false);
                }
            }

            m_waitingForResponse = true;
//            m_running = true;
            m_actionTimer.start(ACTION_TIMEOUT);
        }
        else
        {
            m_actionTimer.start(ACTION_TIMEOUT);
//            m_waitingForResponse = true;
            bool retval;

            if(m_isfbActionType == 1)
            {
                retval = m_server->writeToISF(m_fileId, 0, m_data);

                if(retval)
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ISFBAction, successfully wrote data to file" << QString::number(m_fileId, 16).toUpper();
                }
            }
            else
            {
                retval = m_server->readFromISF(m_fileId, 0, 0, m_data);

                if(retval)
                {
                    /// send read data to backend
                    emit readResult(m_fileId, m_data);

                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ISFBAction, successfully read data from file" << QString::number(m_fileId, 16).toUpper();
                }
            }

            m_actionTimer.stop();
            /// If the Action was successful, change the state
            if(retval)
            {
                this->stateDone();
            }
            else
            {
                if(m_isfbActionType == 1)
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. ISFBAction, failed to write data to local file" << QString::number(m_fileId, 16);
                    //emit actionFailed(m_actionID, m_local, "ISFBAction, failed to write data to local file 0x" + QString::number(m_fileId, 16), m_actionDetails);
                    if(incrementFailCounter("Failed to write data to local file 0x" + QString::number(m_fileId, 16)))
                    {
                        /// Try again
                        this->run();
                    }
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. ISFBAction, failed to read data from local file" << QString::number(m_fileId, 16);
                    //emit actionFailed(m_actionID, m_local, "ISFBAction, failed to read data from local file 0x" + QString::number(m_fileId, 16), m_actionDetails);
                    if(incrementFailCounter("Failed to read data from to local file 0x" + QString::number(m_fileId, 16)))
                    {
                        /// Try again
                        this->run();
                    }
                }
            }
        }
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Action in an unknown state!";
        break;
    }
}

APFirmwareAction::APFirmwareAction(const QMap<QString, QVariant> &action) : Action(action)
{
    m_firmwareType      = action.value("FirmwareType").toString();
    m_firmwareVersion   = action.value("FirmwareVersion").toString();

    m_firmwareData      = QByteArray::fromBase64(action.value("FirmwareData").toByteArray());

//    foreach(QVariant var, action.value("FirmwareData").toList())
//    {
//        /// @todo Check if the conversion succeeds
//        m_firmwareData.append(var.toUInt());
//    }

    /// If the map doesn't have a "State" value, set m_state to default
    /// If it has "State" value, then it was already set in the base class constructor and we don't set it here
    if(!action.contains("State"))
    {
        m_state = 2;
    }
}

QVariantMap APFirmwareAction::toMap() const
{
    QVariantMap map = Action::toMap();
    map.insert("FirmwareType", m_firmwareType);
    map.insert("FirmwareVersion", m_firmwareVersion);
//    QVariantList firmwareData;
//    for(int i = 0; i < m_firmwareData.count(); i++)
//    {
//        firmwareData.append((uint)(m_firmwareData.data()[i]));
//    }
//    map.insert("FirmwareData", firmwareData);
    map.insert("FirmwareData", m_firmwareData.toBase64());
    return map;
}


void APFirmwareAction::run()
{
    switch(m_state)
    {
        case 2:
        {
            /// Check firmware type
            if(m_firmwareType == "Cc430")
            {
                /// Close MPipe connection for the duration of the update
                m_client->closeSerialport();
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe closed for CC430 firmware update";

                /// Delete possible older backup
                if(QFile::exists("CC430FW_old"))
                {
                    if(!QFile::remove("CC430FW_old"))
                    {
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to delete old CC430 backup firmware file!";
                        emit actionFailed(m_actionID, m_local, "Failed to delete old CC430 backup firmware file", m_actionDetails);

                        /// Reconnect MPipe connection
                        m_client->openSerialport();
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe connection opened";
                        return;
                    }
                }

                /// Rename old backup
                if(QFile::exists("CC430FW"))
                {
                    if(!QFile::rename("CC430FW","CC430FW_old"))
                    {
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename CC430 backup firmware file!";
                        emit actionFailed(m_actionID, m_local, "Failed to rename CC430 backup firmware file", m_actionDetails);

                        /// Reconnect MPipe connection
                        m_client->openSerialport();
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe connection opened";
                        return;
                    }
                }

                /// Write the data to file
                QFile file("CC430FW");
                if(!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to open CC430FW file for writing new CC430 firmware!";
                    emit actionFailed(m_actionID, m_local, "Failed to open CC430FW file for writing new CC430 firmware", m_actionDetails);

                    /// Reconnect MPipe connection
                    m_client->openSerialport();
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe connection opened";
                    return;
                }

                /// Write data to file
                int bytesWritten = 0;
                int tries = 0;
                do
                {
                    bytesWritten += file.write(m_firmwareData.data() + bytesWritten, m_firmwareData.length() - bytesWritten);
                } while(bytesWritten < m_firmwareData.length() && ++tries < 20);

                /// Check if all data was written or if the write "timed out"
                if(bytesWritten >= m_firmwareData.length())
                {
                    file.flush();
                    file.close();
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to write new CC430 firmware to file!";
                    file.close();
                    emit actionFailed(m_actionID, m_local, "Failed to write new CC430 firmware to file", m_actionDetails);

                    /// Reconnect MPipe connection
                    m_client->openSerialport();
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe connection opened";
                    return;
                }

                /// Update firmware
                QString arguments = "./CC430Programmer -f CC430FW -s ";
#ifdef Q_WS_QWS

#if CONTROLLER_LOGIC == CL_P2D
                arguments.append("/dev/ttySP1 -e");
#else
                arguments.append("/dev/ttyO0 -e");
#endif

#else
                arguments.append("/dev/ttyUSB0 -d");
#endif
                QProcess *programmer = new QProcess();
                int retval = 0, i = 0;
                QProcess::ExitStatus status = QProcess::NormalExit;
//                programmer->setStandardOutputFile("test");
                do
                {
                    programmer->start(/*"CC430Programmer", */arguments);
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware update started";
                    /// @todo make the updating asynchronous by connecting QProcess finished to a new APFirmwareAction callback and then checking the exitcode there!
                    if(!programmer->waitForFinished(100000))
                    {
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware timed out, retrying";
                        /// Programmer hanged, call terminate
                        programmer->terminate();
                        if(!programmer->waitForFinished(5000))
                        {
                            /// Still no response, call kill
                            programmer->kill();
                        }
//                        retval == -1;
                    }
                    /// Check program output
                    retval = programmer->exitCode();
                    status = programmer->exitStatus();
                } while(((retval != 0) || (status != QProcess::NormalExit)) && (++i < 5));

//                qDebug() << status;

                delete programmer;
                /// Check if the update was successful
                if(retval == 0 && status == QProcess::NormalExit)
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware update successful";
                    /// Update successful, remove old backup file
                    if(!QFile::remove("CC430FW_old"))
                    {
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to delete old backup file!";
//                        return;
                    }
                    /// Reconnect MPipe connection
                    m_client->openSerialport();
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe connection opened";
                    /// Go to next state
                    this->stateDone();
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware update failed, reverting to backup.";
                    /// Update failed, try to program the old backup to the CC430
                    /// Delete the new file
                    if(!QFile::remove("CC430FW"))
                    {
//                            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename CC430 backup firmware file!";
//                            emit actionFailed(m_actionID, m_local, "Failed to rename CC430 backup firmware file", m_actionDetails);
//                            return;
                    }

                    retval = i = 0;
                    arguments.clear();
                    arguments = "./CC430Programmer -f CC430FW_old -s ";
#ifdef Q_WS_QWS

#if CONTROLLER_LOGIC == CL_P2D
                    arguments.append("/dev/ttySP1 -e");
#else
                    arguments.append("/dev/ttyO0 -e");
#endif

#else
                    arguments.append("/dev/ttyUSB0 -d");
#endif
                    QProcess *programmer = new QProcess();
                    do
                    {
                        programmer->start(arguments);
                        /// @todo make the updating asynchronous by connecting QProcess finished to a new APFirmwareAction callback and then checking the exitcode there!
                        /// @note Does the above benefit us at all? We can't do anything while the updating is in progress anyway?
                        /// @todo Make the timeout modifiable/dynamic
                        if(!programmer->waitForFinished(100000))
                        {
                            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware timed out, retrying";
                            /// Programmer hanged, call terminate
                            programmer->terminate();
                            if(!programmer->waitForFinished(5000))
                            {
                                /// Still no response, call kill
                                programmer->kill();
                            }
                        }
                        /// Check program output
                        retval = programmer->exitCode();
                        status = programmer->exitStatus();
                    } while(((retval != 0) || (status != QProcess::NormalExit)) && (++i < 5));


                    delete programmer;
                    m_done = true;
                    /// Check if the update was successful
                    if(retval == 0 && status == QProcess::NormalExit)
                    {
                        /// Update successful, rename backup file
                        if(!QFile::rename("CC430FW_old","CC430FW"))
                        {
//                            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename CC430 backup firmware file!";
//                            emit actionFailed(m_actionID, m_local, "Failed to rename CC430 backup firmware file", m_actionDetails);
//                            return;
                        }
                        /// inform backend
                        emit actionFailed(m_actionID, m_local, "Failed to update CC430 firmware, reverted to backup", m_actionDetails);
                    }
                    else
                    {
                        /// Oh noes! No running program in the CC430!
                        /// inform backend
                        emit actionFailed(m_actionID, m_local, "FATAL ERROR! Failed to update CC430 firmware! Also failed to revert to backup!", m_actionDetails);
                        /// @todo Should we have another way to inform the backend about this?
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "FATAL ERROR! Could not program backup file to CC430";
//                        QString error(QTime::currentTime().toString("HH:mm:ss.zzz") + ":" + "FATAL ERROR! Could not program backup file to CC430");
//                        qFatal(error.toAscii().data);
                    }
                    /// Reconnect MPipe connection
                    m_client->openSerialport();
    //                m_client->closeSerialport();
    //                m_client->openSerialport();
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe connection opened";
                    /// Wait for a while so the uC boots up
                    /// @todo Wait for the "START" logger message that the uC sends after it has booted up
                    Client::SleeperThread::msleep(2000);
                }
            }
            else if(m_firmwareType == "AccessPoint")
            {
                /// Write the data to file
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, writing new AP firmware to disk";
                QFile file("Controller_new");
                if(!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to open Controller_new file for writing new firmware!";
                    if(incrementFailCounter("Failed to open Controller_new file for writing new firmware"))
                    {
                        /// Retry
                        this->run();
                    }
                    return;
                }

                /// Write data to file
                int bytesWritten = 0;
                int tries = 0;
                do
                {
                    bytesWritten += file.write(m_firmwareData.data() + bytesWritten, m_firmwareData.length() - bytesWritten);
                } while(bytesWritten < m_firmwareData.length() && ++tries < 20);

                /// Check if all data was written or if the write "timed out"
                if(bytesWritten >= m_firmwareData.length())
                {
                    file.flush();
                    file.close();
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to write all data to new AP firmware file!";
                    file.close();
                    if(incrementFailCounter("Failed to write all data to new AP firmware file"))
                    {
                        /// Retry
                        this->run();
                    }
                    return;
                }

                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, wrote new AP firmware to disk. Deleting old backup";
                /// Delete old backup
                if(QFile::exists("Controller_old"))
                {
                    if(!QFile::remove("Controller_old"))
                    {
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, failed to delete old backup file.";
//                        return;
                    }
                }

                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, deleted old backup. Backing up current version.";
                /// Rename current program file
                if(!QFile::rename("Controller","Controller_old"))
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename current program file!";
//                    return;
                }

                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, current version backed up. Renaming new version as \"Controller\".";
                /// Rename new program file
                if(!QFile::rename("Controller_new","Controller"))
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename new program file, reverting to backup!";
                    QFile::rename("Controller_old","Controller");    /// @todo Check return value!
                    if(incrementFailCounter("Failed to rename new program file, reverting to backup"))
                    {
                        /// Retry
                        this->run();
                    }
                    return;
                }

                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, AP FW updated, restarting software.";
//                this->stateDone();
                /// Decrement state and emit saveAndReboot
                m_state--;
                emit saveAndReboot();
            }
            else
            {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! APFirmwareAction has an incorrect/unsupported firmware type!";
                m_done = true;
                emit actionFailed(m_actionID, m_local, "APFirmwareAction has an incorrect/unsupported firmware type", m_actionDetails);
            }
            break;
        }

        case 1:
        {
            /// @todo Check if the update was successful and redo it if necessary
            if(m_firmwareType == "Cc430")
            {
                /// Write APID
                int i = 0;
                while(i < 10 && !m_server->setUID(m_apID.toULongLong(0, 16)))
                {
                    Client::SleeperThread::msleep(10);
                    i++;
                }

                if(i >= 10)
                {
                    /// Wrong UID!
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Could not write the UID to the gateway after firmware update!";
                }

                /// Read the firware version from ISFB file 0x01
                bool ok = false;
                QString version;
                i = 0;
                while(!ok && i < 10)
                {
                    version = m_server->firmwareAndVersion(ok);
                    i++;
                }

                if(ok)
                {
                    if(version != m_firmwareVersion)
                    {
                        /// Version mismatch
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! CC430 firmware update failed, version number mismatch!";
//                        emit actionFailed(m_actionID, m_local, "CC430 firmware update error, version number mismatch!", m_actionDetails);
                        /// @test Don't do anything while testing, in the final version we should inform the backend and retry the update (a few times)
    //                    /// Go to previous state so we can try again
    //                    /// @todo Add some sort of counter here so we don't retry infinitely!
    //                    m_state++;
                    }
    //                else
    //                {
                        /// Update successful
                        this->stateDone();
    //                }
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Could not check the CC430 firmware version, update possibly failed!";
                    m_done = true;
                    emit actionFailed(m_actionID, m_local, "Could not check the CC430 firmware version after update. Update possibly failed", m_actionDetails);
//                    this->stateDone();
                }
            }
            else if(m_firmwareType == "AccessPoint")
            {
                if(m_firmwareVersion != VERSION)
                {
                    /// Version mismatch
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Controller update failed, version number mismatch!";
                    emit actionFailed(m_actionID, m_local, "AccessPoint firmware update error, version number mismatch!", m_actionDetails);
                    /// @test Don't do anything while testing, in the final version we should inform the backend and retry the update (a few times)
//                    /// Go to previous state so we can try again
//                    /// @todo Add some sort of counter here so we don't retry infinitely!
//                    m_state++;
//                    /// Is this safe???
//                    this->run();
                }
//                else
//                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Controller update successful!";
                    /// Update successful
                    this->stateDone();
//                }
            }
            break;
        }

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Action in an unknown state!";
        break;
    }
}

