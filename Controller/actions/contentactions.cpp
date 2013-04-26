#include "contentactions.h"
#include "controller_conf.h"

ContentAction::ContentAction(const QMap<QString, QVariant> &action) : Action(action)
{
    m_contentActionType = (ContentAction::ContentActionType)action.value("ContentActionType").toInt();
}

ContentAction::ContentAction(ContentAction::ContentActionType contentActionType)
    : Action(Action::ContentActionType)
{
    m_contentActionType = contentActionType;
}


void ContentAction::displayDeviceResult(bool status)
{
    m_actionTimer.stop();
    QObject::disconnect(m_display, SIGNAL(result(bool)), this, SLOT(displayDeviceResult(bool)));
    m_waitingForResponse = false;
    resetRadioFailCounter();
    if(status)
    {
//        resetFailCounter();
        this->stateDone();
    }
    else
    {
        if(incrementFailCounter(""))
        {
            this->run();
        }
    }
}

void ContentAction::basicCommunicationMessageSent(bool status)
{
    m_actionTimer.stop();
//    m_comm->disconnectCallbacks(this);
    QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)));
    QObject::disconnect(m_comm, SIGNAL(messageSent(bool)), this, SLOT(basicCommunicationMessageSent(bool)));
    m_waitingForResponse = false;
    if(status)
    {
//        resetFailCounter();
        this->stateDone();
    }
    else
    {
        if(incrementFailCounter(""))
        {
            this->run();
        }
    }
}



UploadContentAction::UploadContentAction(const QMap<QString, QVariant> &action) : ContentAction(action)
{
//    m_showScreen = action.value("ShowScreen").toBool();
    QVariantList contents = action.value("UploadContents").toList();

    if(contents.isEmpty())
    {
        /// ERROR!!!!
        return;
    }
//    /// Parse the common data
////    m_pktNum            = contents.at(0).toMap().value("PacketNumber").toUInt();
//    m_totalPktNum       = contents.at(0).toMap().value("TotalPacketNumber").toUInt();
//    m_contentType       = (Client::ContentType)contents.at(0).toMap().value("ContentType").toInt();
//    m_contentNumber     = contents.at(0).toMap().value("ContentNumber").toUInt();
////    m_packetSerialNum   = contents.at(0).toMap().value("PacketSerialNumber").toUInt();
//    m_packetSerialNum   = contents.at(0).toMap().value("PacketSerialNumber").toUInt();
////    m_contentData       = QByteArray::fromBase64(contents.at(0).toMap().value("Payload").toByteArray());
//#if QT_VERSION >= 0x040700
//    m_contentData.reserve(m_totalPktNum);
//#endif
    /// Parse the payload chunks
    foreach(QVariant content, contents)
    {
//        m_contentData.append(QByteArray::fromBase64(content.toMap().value("Payload").toByteArray()));
        m_contentPackets.append(ContentPacket(content.toMap()));
    }
    m_state = 2;
    m_currentPacketIndex = 0;

    m_actionDetails = "Upload Content Action";
//    switch(m_contentType)
//    {
//        case Client::ImagePHType:
//        m_actionDetails = "Upload Image placeholder Content Action";
//        break;

//        case Client::TextPHType:
//        m_actionDetails = "Upload Text placeholder Content Action";
//        break;

//        case Client::LayoutType:
//        m_actionDetails = "Upload Layout Content Action";
//        break;

//        case Client::CompressionType:
//        m_actionDetails = "Upload Compression Content Action";
//        break;

//        case Client::FontType:
//        m_actionDetails = "Upload Font Content Action";
//        break;

//        case Client::TextType:
//        m_actionDetails = "Upload Text Content Action";
//        break;

//        case Client::ImageType:
//        m_actionDetails = "Upload Image Content Action";
//        break;

//        case Client::ScreenType:
//        m_actionDetails = "Upload Screen Content Action";
//        break;

//        case Client::RuleType:
//        m_actionDetails = "Upload Advertisement rule Content Action";
//        break;

//        case Client::FirmwareGeckoType:
//        m_actionDetails = "Upload Gecko firmware Content Action";
//        break;

//        case Client::FirmwareCC430Type:
//        m_actionDetails = "Upload CC430 firmware Content Action";
//        break;

//        default:
//        break;
//    }
}

UploadContentAction::UploadContentAction(QList<ContentPacket> contents) : ContentAction(ContentAction::UploadContentActionType)
{
    m_currentPacketIndex = 0;
    m_contentPackets = contents;
}


void UploadContentAction::basicCommunicationShellCommandResult(qulonglong tagID, uchar rssi, uchar sourcePort, uchar destinationPort, const QByteArray &data)
{
    Q_UNUSED(rssi);
    Q_UNUSED(data);
    /// Check tagID
    if(tagID != m_targetID.toULongLong(0, 16))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: Shell command response received from different tag than expected. ID:" << m_targetID.toULongLong(0, 16);
        /// Can we just ignore this?
        return;
    }

    m_actionTimer.stop();
//    m_comm->disconnectCallbacks(this);
    QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)));
    QObject::disconnect(m_comm, SIGNAL(shellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray)), this, SLOT(basicCommunicationShellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray)));
    m_waitingForResponse = false;
    resetRadioFailCounter();
    /// Send rssi data to backend
//    emit uploadRSSI(QString::number(tagID, 16).toUpper(), (qint8)rssi);

    /// Check source-/destination ports
    if(sourcePort == destinationPort)
    {
//        resetFailCounter();
        /// Check if we have sent all packets
//        if(++m_currentPktNum < m_totalPktNum)
        if(++m_currentPacketIndex < m_contentPackets.length())
        {
            this->run();
        }
        else
        {
            if(m_contentActionType != ContentAction::UploadAndShowContentActionType && m_state == 2)
            {
                /// If the data was sent as broadcast (which we most likely didn't since we are in this callback) then don't send the endpacket either
                if(!m_broadcast)
                {
                    m_state--;
                    this->stateDone();
                }
                else
                {
                    m_state = 0;
                    /// Action is done, call base class run()
                    Action::run();
                }
            }
            else this->stateDone();
        }
    }
    else
    {
        if(incrementFailCounter(""))
        {
            this->run();
        }
    }
}



void UploadContentAction::basicCommunicationMessageSent(bool status)
{
    Q_UNUSED(status);
    QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)));
    QObject::disconnect(m_comm, SIGNAL(messageSent(bool)), this, SLOT(basicCommunicationMessageSent(bool)));
    m_actionTimer.stop();
//    m_comm->disconnectCallbacks(this);
    m_waitingForResponse = false;

    /// @todo We might not want to try the same packet again even if it failed (we might actually need to stop trying completely in case of fail!)
//    if(status)
//    {
        /// Check if we have sent all packets
        if(++m_currentPacketIndex < m_contentPackets.length())
        {
            this->run();
        }
        else
        {
            /// Check if we need to send a show screen message as well, if not decrement the m_state variable before calling stateDone()
    //            if(!m_showScreen) m_state--;
            if(m_contentActionType != ContentAction::UploadAndShowContentActionType && m_state == 2)
            {
                /// If the data was sent as broadcast (which it most likely was since we are in this callback) then don't send the endpacket either
                if(!m_broadcast)
                {
                    m_state--;
                    this->stateDone();
                }
                else
                {
                    m_state = 0;
                    /// Action is done, call base class run()
                    Action::run();
                }
            }
            else this->stateDone();
        }
//    }
//    else
//    {
//        if(incrementFailCounter())
//        {
//            this->run();
//        }
//    }
}

void UploadContentAction::announcementOfFile(const MPipeMessage &message)
{
    /// Check state
    if(m_state == 0)
    {
        MPipe_AnnouncementOfFile *aof = (MPipe_AnnouncementOfFile*)&message;
        /// Get tag id
        QString uid = aof->getSenderId();//QString::number(aof->getID(), 16).toUpper();
        /// Check uid
        if(m_targetID == uid)
        {
            m_actionTimer.stop();
            QObject::disconnect(m_client, SIGNAL(announcementOfFile(MPipeMessage)), this, SLOT(announcementOfFile(MPipeMessage)));
            resetRadioFailCounter();
            /// Get AoF data
            QByteArray aofData;
            quint8     fileID;
            quint8     offset;
            if(!aof->getPayloadData(fileID, offset, aofData))
            {
                /// Failed to extract AoF data from message (erroneous message?). Ignore message
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Erroneous Announcement of file message received from tag UID:" << uid << "Ignoring";
                return;
            }

            /// Check what file was sent in AoF
            if(fileID == 0x20)  /// flags & voltage
            {
                /// No need to send this data here, it's already done in the Core message handler (should it be done here in the future instead though?)
    //            /// Get RSSI value from AoF message
    //            qint8 rssi = aof->getRSSI();

    //            /// Extract raw voltage data from read data
    //            qint16 voltage = (quint8)aofData.data()[1];

    //            /// Send status data to backend
    //            emit uploadRawStatus(rssi, voltage);

                m_waitingForResponse = false;
                m_running = false;

                /// Check flags
                if(m_contentActionType == ContentAction::UploadAndShowContentActionType && (aofData.data()[0] & 0x33) == 0x03)  /// With Show Screen
                {
                    /// Action is done, call base class run()
                    Action::run();
                }
                else if(m_contentActionType == ContentAction::UploadContentActionType && (aofData.data()[0] & 0x33) == 0x02)    /// Without Show Screen
                {
                    /// Action is done, call base class run()
                    Action::run();
                }
                else
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "UploadAndShowContentAction failed, restarting!";
                    /// Restart Action(?)
                    m_state = 2;
                    m_currentPacketIndex = 0;
                    if(incrementFailCounter(""))
                    {
                        this->run();
                    }
                }
            }
            else
            {
                /// Wrong AoF, wat happen? O_o
                if(incrementFailCounter(""))
                {
                    this->run();
                }
            }
        }
        else
        {
            /// AoF was from a different tag, ignore
        }
    }
    else
    {
        /// Wrong state, ignore
    }
}

//ContentUploadAction::ContentUploadAction(const ContentUploadAction &action)
//{
//}

void UploadContentAction::run()
{
    if(m_waitingForResponse) return;
    switch(m_state)
    {
        case 2:
        {
//            m_comm->connectCallbacks(this);
            QObject::connect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)), Qt::UniqueConnection);


            /// Construct a proper Upload Data Shell command QByteArray from the Action parameters
            QByteArray tempData = m_contentPackets.at(m_currentPacketIndex).toByteArray();

            /// Bypass the DisplayDevice interface and use the BasicCommunication interface straight
            if(m_broadcast)
            {
                QObject::connect(m_comm, SIGNAL(messageSent(bool)), this, SLOT(basicCommunicationMessageSent(bool)), Qt::UniqueConnection);
                m_comm->setFrameControlFlags(0x80);
                m_comm->setFrameControlFlagMask(0x80);
                /// Check if we need to send a synctrain
                if(m_syncTrain && !m_running)
//                if(m_syncTrain && m_currentPktNum == 0)
                {
                    m_comm->setClientResponseTimeout(m_syncTrainLength + 500);
                    m_comm->broadcastFastShellCommand((uchar)Client::UploadDataPort, (uchar)Client::UploadDataPort, tempData, true, true);
                }
                else
                {
                    m_comm->setClientResponseTimeout(200);
                    m_comm->broadcastFastShellCommand((uchar)Client::UploadDataPort, (uchar)Client::UploadDataPort, tempData, false, true);
                }
            }
            else
            {
                QObject::connect(m_comm, SIGNAL(shellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray)), this, SLOT(basicCommunicationShellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray)), Qt::UniqueConnection);
                m_comm->setFrameControlFlags(0x80);
                m_comm->setFrameControlFlagMask(0x80);
                /// Check if we need to send a synctrain
                if(m_syncTrain && !m_running)
//                if(m_syncTrain && m_currentPktNum == 0)
                {
                    m_comm->setClientResponseTimeout(m_syncTrainLength + 500);
                    m_comm->setSynctrainLength(m_syncTrainLength);
                    m_comm->unicastFastShellCommand(m_targetID.toULongLong(NULL, 16), (uchar)Client::UploadDataPort, (uchar)Client::UploadDataPort, tempData, true, true);
                }
                else
                {
                    m_comm->setClientResponseTimeout(200);
                    m_comm->unicastFastShellCommand(m_targetID.toULongLong(NULL, 16), (uchar)Client::UploadDataPort, (uchar)Client::UploadDataPort, tempData, false, true);
                }
            }
            m_waitingForResponse = true;
            m_running = true;
            m_actionTimer.start(ACTION_TIMEOUT);
        }
        break;

        case 1:
        m_comm->setFrameControlFlags(0x80);
        m_comm->setFrameControlFlagMask(0x80);
//        m_display->connectCallbacks(this);
        QObject::connect(m_display, SIGNAL(result(bool)), this, SLOT(displayDeviceResult(bool)), Qt::UniqueConnection);
        if(m_syncTrain && !m_running)
        {
            m_comm->setClientResponseTimeout(m_syncTrainLength + 500);
            m_comm->setSynctrainLength(m_syncTrainLength);
            m_display->showScreen(m_targetID.toULongLong(NULL, 16), true, 0);  /// Always show screen 0 in this Action (?)
        }
        else
        {
            m_comm->setClientResponseTimeout(200);
            m_display->showScreen(m_targetID.toULongLong(NULL, 16), false, 0);  /// Always show screen 0 in this Action (?)
        }
        m_waitingForResponse = true;
        m_running = true;
        m_actionTimer.start(ACTION_TIMEOUT);
        break;

        case 0:
        m_comm->setFrameControlFlags(0x00);
        m_comm->setFrameControlFlagMask(0x00);
        m_comm->setClientResponseTimeout(100);
        QObject::connect(m_client, SIGNAL(announcementOfFile(MPipeMessage)), this, SLOT(announcementOfFile(MPipeMessage)), Qt::UniqueConnection);
//        if(m_syncTrain && !m_running)
//        {
//            m_endpoint->endPacket(m_targetID.toULongLong(NULL,16), true);
//        }
//        else
//        {
            m_endpoint->endPacket(m_targetID.toULongLong(NULL,16), false);
//        }
        m_running = true;
        m_actionTimer.start(30000);
//        m_waitingForResponse = false;

//        /// Action done, inform parent object
//        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}

ContentDeleteAction::ContentDeleteAction(const QMap<QString, QVariant> &action) : ContentAction(action)
{
    m_contentType = (Client::ContentType)action.value("DeleteContent").toMap().value("TargetType").toUInt();
    m_dataNumber  = action.value("DeleteContent").toMap().value("TargetNumber").toUInt();

    m_state = 1;
}

void ContentDeleteAction::run()
{
    if(m_waitingForResponse) return;
    switch(m_state)
    {
        case 1:
//        m_display->connectCallbacks(this);
        m_comm->setFrameControlFlags(0x00);
        m_comm->setFrameControlFlagMask(0x00);
        if(m_syncTrain && !m_running)
        {
            m_comm->setClientResponseTimeout(m_syncTrainLength + 500);
            m_display->deleteContent(m_targetID.toULongLong(NULL, 16), true, m_contentType, m_dataNumber);
        }
        else
        {
            m_comm->setClientResponseTimeout(100);
            m_display->deleteContent(m_targetID.toULongLong(NULL, 16), false, m_contentType, m_dataNumber);
        }
        m_waitingForResponse = true;
        m_actionTimer.start(ACTION_TIMEOUT);
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}

ShowScreenAction::ShowScreenAction(const QMap<QString, QVariant> &action) : ContentAction(action)
{
//    QMap <QString, QVariant> content = action.value("ScreenContent").toMap();
    m_screenNumber = action.value("ShowScreenContent").toMap().value("ScreenNumber").toUInt();

    if(action.value("ShowScreenContent").toMap().contains("ContentSerialNumber"))
    {
        m_contentSerialNumber = action.value("ShowScreenContent").toMap().value("ContentSerialNumber").toInt();
    }
    else
    {
        m_contentSerialNumber = -1;
    }

    m_state = 1;
}

void ShowScreenAction::run()
{
    if(m_waitingForResponse) return;
    switch(m_state)
    {
        case 1:
        m_comm->setFrameControlFlags(0x80);
        m_comm->setFrameControlFlagMask(0x80);
//        m_display->connectCallbacks(this);
        QObject::connect(m_display, SIGNAL(result(bool)), this, SLOT(displayDeviceResult(bool)));
        m_comm->setClientResponseTimeout(100);
        m_display->showScreen(m_targetID.toULongLong(NULL, 16), false, m_screenNumber);
        m_waitingForResponse = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}







ContentPacket::ContentPacket(const QVariantMap &content)
{
//    QVariantList contents = action.value("UploadContents").toList();

//    if(content.toMap().isEmpty())
//    {
//        /// ERROR!!!!
//        return;
//    }

    /// Parse the common data
    m_pktNum            = content.value("PacketNumber").toUInt();
    m_totalPktNum       = content.value("TotalPacketNumber").toUInt();
    m_contentType       = (Client::ContentType)content.value("ContentType").toInt();
    m_contentNumber     = content.value("ContentNumber").toUInt();
#if CONTROLLER_LOGIC == CL_SC1
    m_packetRevisionNum = content.value("PacketRevisionNumber").toUInt();
#elif CONTROLLER_LOGIC == CL_ES
    m_packetRevisionNum = content.value("PacketSerialNumber").toUInt();
#endif
    m_contentData       = QByteArray::fromBase64(content.value("Payload").toByteArray());
}

QByteArray ContentPacket::toByteArray() const
{
    /// @todo This class could actually be just a single QByteArray that is build from the different attributes when constructed
    QByteArray tempData;
    tempData.reserve(m_contentData.length() + 9);   /// Does this help at all?
    tempData.append((char)m_contentData.length());
    tempData.append(*((quint8*)(&m_pktNum)+1));
    tempData.append(*(quint8*)&m_pktNum);
    tempData.append(*((quint8*)(&m_totalPktNum)+1));
    tempData.append(*(quint8*)&m_totalPktNum);
    tempData.append((char)m_contentType);
    tempData.append((char)m_contentNumber);
    tempData.append(*((quint8*)(&m_packetRevisionNum)+1));
    tempData.append(*(quint8*)&m_packetRevisionNum);
    tempData.append(m_contentData);

    return tempData;
}

QVariantMap ContentPacket::toMap() const
{
    QVariantMap map;
    map.insert("PacketNumber", m_pktNum);
    map.insert("TotalPacketNumber", m_totalPktNum);
    map.insert("ContentType", m_contentType);
    map.insert("ContentNumber", m_contentNumber);
    map.insert("PacketRevisionNumber", m_packetRevisionNum);
    map.insert("Payload", m_contentData.toBase64());    /// Base64 conversion done for compatibility

    return map;
}


