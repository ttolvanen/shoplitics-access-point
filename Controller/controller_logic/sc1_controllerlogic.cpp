#include "sc1_controllerlogic.h"
#include "clientcommunicationhandler.h"

ControllerLogic::ControllerLogic(ClientCommunicationHandler *commHandler) :
    QObject((QObject*)commHandler)
{
    m_commHandler = commHandler;
    m_att = 300;
    m_attTimer = new QTimer(this);
    m_attTimer->setSingleShot(true);
    m_attTimer->setInterval(m_att);
}

void ControllerLogic::messageHandler(const MPipeMessage &receivedMsg)
{
    /// Check if this was an announcement of file message
    if(receivedMsg.DirectiveID() == ALP::DirID_Response && receivedMsg.DirectiveCMD() == ALP::DirCMD_AnnouncementOfFile)
    {
        /// Check if there is already a pending AP action
//        if(m_pendingAction != NULL)
//        {
//            /// @todo Something?
//            return;
//        }

        MPipe_AnnouncementOfFile *aof = (MPipe_AnnouncementOfFile*)&receivedMsg;
        /// Get tag id
        quint64 uid = aof->getID();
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

        /// Check if we have this tag in the tag list
        if(!m_commHandler->m_tags.contains(uid))
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Announcement of file message received from an new tag. UID:" << uid;
            /// New tag found, inform backend
//            emit newTagFound(uid);

            /// Add new tag to list
            Tag* tag = new Tag(uid, m_commHandler->m_endpoint, m_commHandler->m_comm);
            /// Connect deleteActionFromBackend signal
            QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SIGNAL(actionDone(QString)));
            m_commHandler->m_tags.insert(uid, tag);
        }

        /// Check what file was sent in AoF
        if(fileID == 0x20)  /// Normal AoF (flags & voltage)
        {
            /// Send tag status data to backend
//            emit sendTagRSSIToBackend(uid, aof->getRSSI());
            /// Calculate voltage from received relative value
            float voltage = m_commHandler->m_tags.value(uid)->getVoltageBase() * (float)aofData.data()[1];
//            float voltage = tag->getVoltageBase() * (float)aof->getVoltage();
//            emit sendTagVoltageToBackend(uid, voltage);
//            emit sendTagStatusToBackend(uid, aof->getRSSI(), voltage);

            /// Call tag's action handler
            m_commHandler->m_tags.value(uid)->actionHandler();
        }
        else if(fileID == 0xB3) /// Tag location message
        {
            /// Check if ATT Timer is running
            /// @todo If it's not do we just ignore the message?
            if(m_attTimer->isActive())
            {
                /// Check if there is enough data in the message to parse from
                if(aofData.length() < 3) return;
                /// Get the tag's current content serial number from the message data and update the Tag object's value
                quint16 contentSerialNo = qFromBigEndian<quint16>((uchar*)aofData.data());
                ((SC_Tag*)m_commHandler->m_tags.value(uid))->setContentSerialNo(contentSerialNo);

                /// Get the tag's currently shown screen number from the message data
                quint8 currentScreen = aofData.data()[2];

                /// Extract the (possible) beacon data from the message
    //            int beaconCount = (aofData.length() - 3) / 3;
                for(int i = 3; i+2 < aofData.length(); i+=3)
                {
                    quint16 vid = qFromBigEndian<quint16>((uchar*)(aofData.data() + i));
                    quint8 rssi = aofData.data()[i+2];
                }
            }
        }
    }
    /// Check if this was a TX Done message
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_TXDone)
    {
        /// @todo Decide the TXDone sent message value with Antti
//        if(((MPipe_Agaidi_TXDone*)(&receivedMsg))->sentMessage == 0xA0)     /// Sync message
        {
            /// Check if ATT timer is already running (shouldn't be)
            if(!m_attTimer->isActive())
            {
                m_attTimer->start();
            }
            else
            {
                /// @todo Timer already running, what should we do?
            }
        }
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Message received from DASH7Client interface. DirID:" << receivedMsg.DirectiveID() << " DirCMD:" << receivedMsg.DirectiveCMD();
    }
}

void ControllerLogic::attElapsed()
{
    /// @todo Get data from somewhere!
    QByteArray data;
    m_commHandler->m_server->writeToISF(0xA9, 0, data);
}

void ControllerLogic::actionHandler(Action *action)
{
    if(action->isRunning()) return;
    switch(action->type())
    {
        case Action::ImageChangeActionType:
        switch(action->state())
        {
            case 2:
            m_commHandler->m_display->connectCallbacks(this);
            m_commHandler->m_comm->setFlags(0x80);
            m_commHandler->m_comm->setFlagMask(0x80);
            m_commHandler->m_comm->setClientResponseTimeout(100);
            m_commHandler->m_display->uploadImage(action->targetID().toULongLong(NULL, 16), false, ((ImageChangeAction*)action)->m_imageNumber, ((ImageChangeAction*)action)->m_width,
                                                  ((ImageChangeAction*)action)->m_height, ((ImageChangeAction*)action)->m_depth,
                                                  (uchar)((ImageChangeAction*)action)->m_compressionType, ((ImageChangeAction*)action)->m_imageData);
            action->setRunning(true);
            break;

            /// @todo Use "show screen" instead of "show image"
            case 1:
            m_commHandler->m_display->connectCallbacks(this);
            m_commHandler->m_comm->setClientResponseTimeout(100);
            m_commHandler->m_display->showImage(m_targetID.toULongLong(NULL, 16), false, m_imageNumber);
            action->setRunning(true);
            break;

            case 0:
            action->setDone();
            break;

            default:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
            break;
        }
        break;

        case Action::ISFBWriteActionType:
        switch(m_state)
        {
            case 1:
            m_commHandler->m_comm->connectCallbacks(this);
            m_commHandler->m_comm->setFlags(0x80);
            m_commHandler->m_comm->setFlagMask(0x80);
            m_commHandler->m_comm->setClientResponseTimeout(100);
            m_commHandler->m_comm->write(action->targetID().toULongLong(NULL, 16), ((ISFBWriteAction*)action)->m_fileID, ALP::ISFB, 0, ((ISFBWriteAction*)action)->m_fileData, false);
            action->setRunning(true);
            break;

            case 0:
            action->setDone();
            break;

            default:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
            break;
        }
        break;

        case Action::APParameterActionType:
        break;

        case Action::ImageUploadActionType:
        switch(m_state)
        {
            case 1:
            m_commHandler->m_display->connectCallbacks(this);
            m_commHandler->m_comm->setFlags(0x80);
            m_commHandler->m_comm->setFlagMask(0x80);
            m_commHandler->m_comm->setClientResponseTimeout(100);
            m_commHandler->m_display->uploadImage(m_targetID.toULongLong(NULL, 16), false, m_imageNumber, m_width, m_height, m_depth, (uchar)m_compressionType, m_imageData);
            action->setRunning(true);
            break;

            case 0:
            /// Action done, inform Tag object
            Action::run();
            break;

            default:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
            break;
        }
        break;

        case Action::FontUploadActionType:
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
        break;

        case Action::TextPlaceholderUploadActionType:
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
        break;

        case Action::TextUploadActionType:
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
        break;

        case Action::ImagePlaceholderUploadActionType:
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
        break;


        case Action::ScreenUploadActionType:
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
        break;

        case Action::LayoutUploadActionType:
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
        break;

        case Action::ContentUploadActionType:
        switch(m_state)
        {
            case 1:
            {
                m_comm->connectCallbacks(this);
                m_comm->setClientResponseTimeout(100);
                /// Construct a proper Upload Data Shell command QByteArray from the Action parameters
                QByteArray tempData;
                tempData.reserve(m_contentData.length() + 9);   /// Does this help at all?
                tempData.append((char)m_contentData.length());
                tempData.append(*((quint8*)(&m_pktNum)+1));
                tempData.append(*(quint8*)&m_pktNum);
                tempData.append(*((quint8*)(&m_totalPktNum)+1));
                tempData.append(*(quint8*)&m_totalPktNum);
                tempData.append((char)m_contentType);
                tempData.append((char)m_contentNumber);
                tempData.append(*((quint8*)(&m_contentSerialNum)+1));
                tempData.append(*(quint8*)&m_contentSerialNum);
                tempData.append(m_contentData);
                /// Bypass the DisplayDevice interface and use the BasicCommunication interface straigth
                if(m_broadcast)
                {
                    m_comm->setFlags(0x00);
                    m_comm->setFlagMask(0x00);
                    m_comm->broadcastFastShellCommand((uchar)Client::UploadDataPort, (uchar)Client::UploadDataPort, tempData, false, true);
                }
                else
                {
                    m_comm->setFlags(0x80);
                    m_comm->setFlagMask(0x80);
                    m_comm->unicastFastShellCommand(m_targetID.toULongLong(NULL, 16), (uchar)Client::UploadDataPort, (uchar)Client::UploadDataPort, tempData, false, true);
                }
                m_running = true;
            }
            break;

            case 0:
            /// Action done, inform parent object
            Action::run();
            break;

            default:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
            break;
        }
        break;

        case Action::ContentDeleteActionType:
        switch(m_state)
        {
            case 1:
            m_display->connectCallbacks(this);
            m_comm->setFlags(0x80);
            m_comm->setFlagMask(0x80);
            m_comm->setClientResponseTimeout(100);
            m_display->deleteContent(m_targetID.toULongLong(NULL, 16), false, m_contentType, m_dataNumber);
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
        break;

        case Action::ScreenShowActionType:
        switch(m_state)
        {
            case 1:
            m_comm->setFlags(0x80);
            m_comm->setFlagMask(0x80);
            m_display->connectCallbacks(this);
            m_comm->setClientResponseTimeout(100);
            m_display->showScreen(m_targetID.toULongLong(NULL, 16), false, m_screenNumber);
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
        break;

        case Action::GetContentActionType:
        switch(action->state())
        {
            case 2:
            emit getContent(m_commHandler->m_apID);
            action->setRunning(true);
            break;

            case 1:
            m_comm->setFlags(0x80);
            m_comm->setFlagMask(0x80);
            m_display->connectCallbacks(this);
            m_comm->setClientResponseTimeout(100);
            m_display->showScreen(m_targetID.toULongLong(NULL, 16), false, m_screenNumber);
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
        break;

        default:
        break;
    }
}
