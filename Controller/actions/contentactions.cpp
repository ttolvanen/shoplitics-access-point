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
        if(incrementFailCounter())
        {
            this->run();
        }
    }
}

//void ContentAction::basicCommunicationError(int errorCode)  /// errorCode == Client::ErrorCode
//{
//    m_actionTimer.stop();
////    m_comm->disconnectCallbacks(this);
////    m_comm->disconnect(this, SLOT(basicCommunicationError(int)));
////    m_comm->disconnect(this, SLOT(basicCommunicationShellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray)));
//    QObject::disconnect(m_comm, SIGNAL(error(int)), this, SLOT(basicCommunicationError(int)));
//    QObject::disconnect(m_comm, SIGNAL(shellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray)), this, SLOT(basicCommunicationShellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray)));
//    m_waitingForResponse = false;

//    /// check errorCode
//    if((Client::ErrorCode)errorCode == Client::Timeout)
//    {
//        /// We need to send the synctrain again if there was an error
////        if(m_syncTrain) m_running = false;
//    }

//    qDebug() << "basicCommunicationError Error code:" << errorCode;
//    /// Should we do something else than just call run again?
//    this->run();
//}

void ContentAction::basicCommunicationMessageSent(bool status)
{
    m_actionTimer.stop();
//    m_comm->disconnectCallbacks(this);
    QObject::disconnect(m_comm, SIGNAL(error(int)), this, SLOT(basicCommunicationError(int)));
    QObject::disconnect(m_comm, SIGNAL(messageSent(bool)), this, SLOT(basicCommunicationMessageSent(bool)));
    m_waitingForResponse = false;
    if(status)
    {
//        resetFailCounter();
        this->stateDone();
    }
    else
    {
        if(incrementFailCounter())
        {
            this->run();
        }
    }
}



//void UploadContentAction::basicCommunicationError(int errorCode)  /// errorCode == Client::ErrorCode
//{
//    m_actionTimer.stop();
//    /// @todo FIX THIS!!!
////    m_comm->disconnectCallbacks(this);
////    m_comm->disconnect(this, SLOT(basicCommunicationError(int)));
////    m_comm->disconnect(this, SLOT(basicCommunicationShellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray)));
//    QObject::disconnect(m_comm, SIGNAL(error(int)), this, SLOT(basicCommunicationError(int)));
//    QObject::disconnect(m_comm, SIGNAL(shellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray)), this, SLOT(basicCommunicationShellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray)));
//    m_waitingForResponse = false;


//    /// check errorCode
//    if((Client::ErrorCode)errorCode == Client::Timeout)
//    {
//        /// We need to send the synctrain again if there was an error
//        if(m_syncTrain) m_running = false;
////        m_currentPktNum = 0;
//    }

//    qDebug() << "basicCommunicationError Error code:" << errorCode;
//    /// Should we do something else than just call run again?
//    this->run();
//}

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
    /// Check tagID
    if(tagID != m_targetID.toULongLong(0, 16))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: Shell command response received from different tag than expected. ID:" << m_targetID.toULongLong(0, 16);
        /// Can we just ignore this?
        return;
    }

    m_actionTimer.stop();
//    m_comm->disconnectCallbacks(this);
    QObject::disconnect(m_comm, SIGNAL(error(int)), this, SLOT(basicCommunicationError(int)));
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
        if(incrementFailCounter())
        {
            this->run();
        }
    }
}



void UploadContentAction::basicCommunicationMessageSent(bool status)
{
    QObject::disconnect(m_comm, SIGNAL(error(int)), this, SLOT(basicCommunicationError(int)));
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
        QString uid = aof->getID();//QString::number(aof->getID(), 16).toUpper();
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
                    if(incrementFailCounter())
                    {
                        this->run();
                    }
                }
            }
            else
            {
                /// Wrong AoF, wat happen? O_o
                if(incrementFailCounter())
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
            QObject::connect(m_comm, SIGNAL(error(int)), this, SLOT(basicCommunicationError(int)), Qt::UniqueConnection);


            /// Construct a proper Upload Data Shell command QByteArray from the Action parameters
            QByteArray tempData = m_contentPackets.at(m_currentPacketIndex).toByteArray();
//            quint16 temp;
//            tempData.reserve(m_contentPackets.at(m_currentPacketIndex).contentData().length() + 9);   /// Does this help at all?
//            tempData.append((char)m_contentPackets.at(m_currentPacketIndex).contentData().length());
//            temp = m_contentPackets.at(m_currentPacketIndex).packetNumber();
//            tempData.append(*((quint8*)(&temp)+1));
//            tempData.append(*(quint8*)&temp);
//            temp = m_contentPackets.at(m_currentPacketIndex).totalPacketNumber();
//            tempData.append(*((quint8*)(&temp)+1));
//            tempData.append(*(quint8*)&temp);
//            tempData.append((char)m_contentPackets.at(m_currentPacketIndex).contentType());
//            tempData.append((char)m_contentPackets.at(m_currentPacketIndex).contentNumber());
//            temp = m_contentPackets.at(m_currentPacketIndex).packetRevisionNumber();
//            tempData.append(*((quint8*)(&temp)+1));
//            tempData.append(*(quint8*)&temp);
//            tempData.append(m_contentPackets.at(m_currentPacketIndex).contentData());

            /// Bypass the DisplayDevice interface and use the BasicCommunication interface straight
            if(m_broadcast)
            {
                QObject::connect(m_comm, SIGNAL(messageSent(bool)), this, SLOT(basicCommunicationMessageSent(bool)), Qt::UniqueConnection);
                m_comm->setNetworkFrameFlags(0x80);
                m_comm->setNetworkFrameFlagMask(0x80);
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
                m_comm->setNetworkFrameFlags(0x80);
                m_comm->setNetworkFrameFlagMask(0x80);
                /// Check if we need to send a synctrain
                if(m_syncTrain && !m_running)
//                if(m_syncTrain && m_currentPktNum == 0)
                {
                    m_comm->setClientResponseTimeout(m_syncTrainLength + 500);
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
        m_comm->setNetworkFrameFlags(0x80);
        m_comm->setNetworkFrameFlagMask(0x80);
//        m_display->connectCallbacks(this);
        QObject::connect(m_display, SIGNAL(result(bool)), this, SLOT(displayDeviceResult(bool)), Qt::UniqueConnection);
        if(m_syncTrain && !m_running)
        {
            m_comm->setClientResponseTimeout(m_syncTrainLength + 500);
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
        m_comm->setNetworkFrameFlags(0x00);
        m_comm->setNetworkFrameFlagMask(0x00);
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
        m_comm->setNetworkFrameFlags(0x00);
        m_comm->setNetworkFrameFlagMask(0x00);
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
        m_comm->setNetworkFrameFlags(0x80);
        m_comm->setNetworkFrameFlagMask(0x80);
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



/** @obsolete Obsolete old Actions **/

//GetContentAction::GetContentAction(const QMap<QString, QVariant> &action) : ContentAction(action)
//{
//    m_state = 1;
//    m_currentSerNum = 0;
//}

//void GetContentAction::run()
//{
//    if(m_waitingForResponse) return;
//    switch(m_state)
//    {
//        case 1:
//        /// @todo This doesn't work anymore! All backend requests (that we want a response to) must be made from the Core(?)
//        /// Connect callback
//        QObject::connect(m_backend, SIGNAL(newContent(QVariant)), this, SLOT(backendNewContentCallback(QVariant)), Qt::QueuedConnection);
//        m_backend->getContent(m_targetID.toULongLong(NULL, 16), m_currentSerNum, NULL);
//        m_waitingForResponse = true;
//        m_actionTimer.start(ACTION_TIMEOUT);
//        break;

////        case 1:
////        /// Connect callback
////        QObject::connect(m_backend, SIGNAL(newRules(QVariant)), this, SLOT(backendNewRulesCallback(QVariant)), Qt::QueuedConnection);
////        m_backend->getRules(m_targetID.toULongLong(NULL, 16));
////        m_running = true;
////        m_actionTimer.start();
////        break;

//        case 0:
//        /// Action done, inform Tag object
//        Action::run();
//        break;

//        default:
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
//        break;
//    }
//}

//void GetContentAction::backendNewContentCallback(QVariant data)
//{
//    /// Disconnect callback
//    QObject::disconnect(this, SLOT(backendNewContentCallback(QVariant)));
//    m_waitingForResponse = false;
//    m_actionTimer.stop();

//    emit newContent(data);

//    this->stateDone();
//}

//void GetContentAction::backendNewRulesCallback(QVariant data)
//{
//    /// Disconnect callback
//    QObject::disconnect(this, SLOT(backendNewRulesCallback(QVariant)));
//    m_running = false;

//    emit newRules(data);

//    this->stateDone();
//}

//ImageChangeAction::ImageChangeAction(const QMap<QString, QVariant> &action) : ContentAction(action)
//{
//    m_height      = action.value("Height").toUInt();
//    m_width       = action.value("Width").toUInt();
//    m_depth       = action.value("PixelDepth").toUInt();
//    m_imageNumber = 0;

//    if(action.value("Compression").toInt())
//    {
//        /// Already compressed
//        m_imageData = QByteArray::fromBase64(action.value("Image").toByteArray());
//    }
//    else
//    {
//        m_imageData = QByteArray::fromBase64(action.value("Image").toByteArray());

////        QImage image((uchar*)m_imageData.data(), m_width, m_height, 128, QImage::Format_Mono);
////        image.save("downloaded.bmp");
////        QFile image("data");
////        image.open(QFile::WriteOnly | QFile::Truncate);
////        image.write(m_imageData);
////        image.flush();
////        image.close();

//        QImage image = QImage::fromData(m_imageData).mirrored(true, false);
////        image.save("downloaded.bmp");
//        m_imageData.clear();
//        /// Remove possible extra 0-bytes from end of each line
//        if((image.bytesPerLine() - (image.width() / 8)) > 0)
//        {
//            /// Allocate memory for the QByteArray beforehand
//            m_imageData.reserve((image.width() / 8) * image.height() + 1);
//            for(int i = 0; i < image.height(); i++)
//            {
//                m_imageData.append((char*)image.scanLine(i), (image.width() / 8));
//            }
//        }
//        else
//        {
////    #if QT_VERSION >= 0x040700
////            m_imageData.setRawData((char*)m_image.bits(), m_image.byteCount());
////    #else
//            m_imageData.append((char*)image.bits(), image.byteCount());
////    #endif
//        }
//        /// @note Is it ok to do this compression here in the constructor or should it be done later elsewhere?
//        /// @todo Check return value!
//        DataCompressor::compressData(0x02, m_imageData);

////        QFile file("data");
////        file.open(QFile::WriteOnly | QFile::Truncate);
////        file.write(temp);
////        file.flush();
////        file.close();
////        qDebug() << "File written";
//    }
//    m_compressionType = Client::LZ77;
//    m_state           = 2;
//}



//void ImageChangeAction::run()
//{
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Obsolete Action!";
    /*
    if(m_waitingForResponse) return;
    switch(m_state)
    {
        case 2:
        m_display->connectCallbacks(this);
        m_comm->setNetworkFrameFlags(0x80);
        m_comm->setNetworkFrameFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        m_display->uploadImage(m_targetID.toULongLong(NULL, 16), false, m_imageNumber, m_width, m_height, m_depth, (uchar)m_compressionType, m_imageData);
        m_waitingForResponse = true;
        m_actionTimer.start(ACTION_TIMEOUT);
        break;

        /// @todo Use "show screen" instead of "show image"
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setClientResponseTimeout(100);
        m_display->showImage(m_targetID.toULongLong(NULL, 16), false, m_imageNumber);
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
    }*/
//}





/*
ImageUploadAction::ImageUploadAction(const QMap<QString, QVariant> &action) : ContentAction(action)
{
    QMap <QString, QVariant> content = action.value("ImageContent").toMap();
    m_height      = content.value("Height").toUInt();
    m_width       = content.value("Width").toUInt();
    m_depth       = content.value("PixelDepth").toUInt();
    m_imageNumber = content.value("ImageNumber").toUInt();

    if(content.value("Compression").toInt())
    {
        /// Already compressed
        m_imageData = QByteArray::fromBase64(content.value("Image").toByteArray());
    }
    else
    {
        m_imageData = QByteArray::fromBase64(content.value("Image").toByteArray());
        QImage image = QImage::fromData(m_imageData).mirrored(true, false);
        m_imageData.clear();
        /// Remove possible extra 0-bytes from end of each line
        if((image.bytesPerLine() - (image.width() / 8)) > 0)
        {
            /// Allocate memory for the QByteArray beforehand
            m_imageData.reserve((image.width() / 8) * image.height() + 1);
            for(int i = 0; i < image.height(); i++)
            {
                m_imageData.append((char*)image.scanLine(i), (image.width() / 8));
            }
        }
        else
        {
            m_imageData.append((char*)image.bits(), image.byteCount());
        }

        /// @todo Check return value!
        DataCompressor::compressData(0x02, m_imageData);
    }
    m_compressionType = Client::LZ77;
    m_state           = 1;
}


void ImageUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(1000);
        m_display->uploadImage(m_targetID.toULongLong(NULL, 16), false, m_imageNumber, m_width, m_height, m_depth, (uchar)m_compressionType, m_imageData);
        m_running = true;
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



FontUploadAction::FontUploadAction(const QMap<QString, QVariant> &action) : ContentAction(action)
{
    QMap <QString, QVariant> content = action.value("FontContent").toMap();
    m_fontNumber       = content.value("FontNumber").toUInt();
    m_fontCount        = content.value("FontCount").toUInt();
    m_fontWidth        = content.value("FontWidth").toUInt();
    m_fontHeight       = content.value("FontHeight").toUInt();
    m_asciiIndexOffset = content.value("ASCIIIndexOffset").toUInt();
    m_fontData         = QByteArray::fromBase64(content.value("FontData").toByteArray());
    m_state = 1;
}

void FontUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        m_display->uploadFont(m_targetID.toULongLong(NULL, 16), false, m_fontNumber, m_fontCount, m_fontWidth, m_fontHeight, m_asciiIndexOffset, m_fontData);
//        m_display->uploadImage(m_targetID.toULongLong(NULL, 16), false, m_imageIndex, m_width, m_height, m_depth, (uchar)m_compressionType, m_imageData);
        m_running = true;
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

TextPlaceholderUploadAction::TextPlaceholderUploadAction(const QMap<QString, QVariant> &action) : ContentAction(action)
{
    QMap <QString, QVariant> content = action.value("TextPlaceholderContent").toMap();
    m_textPHNumber  = content.value("PlaceholderNumber").toUInt();
    m_x             = content.value("XCoordinate").toUInt();
    m_y             = content.value("YCoordinate").toUInt();
    m_orientation   = content.value("Orientation").toUInt();
    m_fontNumber    = content.value("FontNumber").toUInt();
    m_maxTextLength = content.value("MaxTextLength").toUInt();

    m_state = 1;
}

void TextPlaceholderUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        m_display->uploadTextPlaceholder(m_targetID.toULongLong(NULL, 16), false, m_textPHNumber, m_x, m_y, m_orientation, m_fontNumber, m_maxTextLength);
        m_running = true;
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

ImagePlaceholderUploadAction::ImagePlaceholderUploadAction(const QMap<QString, QVariant> &action) : ContentAction(action)
{
    QMap <QString, QVariant> content = action.value("ImagePlaceholderContent").toMap();
    m_imagePHNumber = content.value("PlaceholderNumber").toUInt();
    m_x             = content.value("XCoordinate").toUInt();
    m_y             = content.value("YCoordinate").toUInt();
    m_width         = content.value("Width").toUInt();
    m_height        = content.value("Height").toUInt();
    m_orientation   = content.value("Orientation").toUInt();

    m_state = 1;
}

void ImagePlaceholderUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        m_display->uploadImagePlaceholder(m_targetID.toULongLong(NULL, 16), false, m_imagePHNumber, m_x, m_y, m_width, m_height, m_orientation);
        m_running = true;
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

TextUploadAction::TextUploadAction(const QMap<QString, QVariant> &action) : ContentAction(action)
{
    QMap <QString, QVariant> content = action.value("TextContent").toMap();
    m_textNumber = content.value("TextNumber").toUInt();
    m_textData   = content.value("TextData").toByteArray();
    /// @todo Fix this so it works on previous versions also?
#if QT_VERSION >= 0x040700
    /// Replace "\n" & "\0" with '\n' & '\0'
    char newline = '\n';
    char term    = '\0';
    int i = m_textData.indexOf('\\');
    while(i != -1)
    {
        switch(m_textData.data()[i+1])
        {
            case 'n':
            /// Remove backslash
            m_textData.remove(i, 1);
            /// Replace character
            m_textData.replace(i, 1, &newline, 1);
            break;

            case '0':
            /// Remove backslash
            m_textData.remove(i, 1);
            /// Replace character
            m_textData.replace(i, 1, &term, 1);
            break;

            default:
            break;
        }

        i = m_textData.indexOf('\\');
    }
#endif
    /// Add end 0 to the data
    /// @todo Somehow use the 0 that is already in the QByteArray
    m_textData.append((char)0);


    m_state = 1;
}

void TextUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        m_display->uploadText(m_targetID.toULongLong(NULL, 16), false, m_textNumber, m_textData);
        m_running = true;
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

LayoutUploadAction::LayoutUploadAction(const QMap<QString, QVariant> &action) : ContentAction(action)
{
    QMap <QString, QVariant> content = action.value("LayoutContent").toMap();
    m_layoutNumber = content.value("LayoutNumber").toUInt();
//    m_placeholders = content.value("Placeholders").toByteArray();

    foreach(QVariant placeholder, content.value("Placeholders").toList())
    {
        m_placeholders.append(placeholder.toUInt());
    }

    m_state = 1;
}

void LayoutUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        m_display->uploadLayout(m_targetID.toULongLong(NULL, 16), false, m_layoutNumber, m_placeholders);
        m_running = true;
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


ScreenUploadAction::ScreenUploadAction(const QMap<QString, QVariant> &action) : ContentAction(action)
{
    QMap <QString, QVariant> content = action.value("ScreenContent").toMap();
    m_screenNumber = content.value("ScreenNumber").toUInt();
    m_layoutNumber = content.value("LayoutNumber").toUInt();
    m_textsUsed    = content.value("TextsUsed").toBool();
    m_textNumber   = content.value("TextNumber").toUInt();

    foreach(QVariant imageNumber, content.value("ImageNumbers").toList())
    {
        m_imageNumbers.append(imageNumber.toUInt());
    }

    m_state = 1;
}

void ScreenUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        if(m_textsUsed)
        {
            m_display->uploadScreen(m_targetID.toULongLong(NULL, 16), false, m_screenNumber, m_layoutNumber, m_textNumber, m_imageNumbers);
        }
        else
        {
            m_display->uploadScreen(m_targetID.toULongLong(NULL, 16), false, m_screenNumber, m_layoutNumber, m_imageNumbers);
        }
        m_running = true;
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
*/




