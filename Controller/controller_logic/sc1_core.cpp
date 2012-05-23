#include "sc1_core.h"

SC1_Core::SC1_Core(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client, DASH7Server *server, DisplayDevice *disp,
                   BackendRESTConnection *backend, quint64 apID, QObject *parent) :
    ControllerCore(comm, endpoint, client, server, disp, backend, apID, parent)
{
    m_att = 300;
    m_attTimer = new QTimer(this);
    m_attTimer->setSingleShot(true);
    m_attTimer->setInterval(m_att);
}

void SC1_Core::newActions(const QVariant &actionsJSON)
{
//    QVariantList isfbWriteActions   = actionsJSON.toMap()["ISFBWriteAction"].toList();
//    QVariantList imageChangeActions = actionsJSON.toMap()["ImageChangeAction"].toList();

    QVariantList actions = actionsJSON.toMap().value("ISFBWriteAction").toList();
    actions.append(actionsJSON.toMap().value("ImageChangeAction").toList());
    actions.append(actionsJSON.toMap().value("APAction").toList();
    actions.append(actionsJSON.toMap().value("ContentAction").toList();

    /// @todo Figure out which Controller types should accept which Actions

    foreach(QVariant a, actions)
    {
        Action *action;
        switch(a.toMap().value("ActionType").toInt())
        {/*
            case 0: /// ImageChangeAction
            action = new ImageChangeAction(a.toMap());
            break;

            case 2: /// AP Actions
            /// Not implemented yet
            break;

            case 3: /// ISFBWriteAction
            /// @todo Check if it's a read or write action!
            action = new ISFBWriteAction(a.toMap());
            break;
*/
            case 4: /// ContentActions
            switch(a.toMap().value("ContentType").toInt())
            {/*
                /// Show screen
                case 0:
                action = new ScreenShowAction(a.toMap());
                break;

                /// Upload screen
                case 1:
                action = new ScreenUploadAction(a.toMap());
                break;

                /// Upload text
                case 2:
                action = new TextUploadAction(a.toMap());
                break;

                /// Upload image
                case 3:
                action = new ImageUploadAction(a.toMap());
                break;

                /// Upload layout
                case 4:
                action = new LayoutUploadAction(a.toMap());
                break;

                /// Upload image placeholder
                case 5:
                action = new ImagePlaceholderUploadAction(a.toMap());
                break;

                /// Upload text placeholder
                case 6:
                action = new TextPlaceholderUploadAction(a.toMap());
                break;

                /// Upload font
                case 7:
                action = new FontUploadAction(a.toMap());
                break;

                /// Delete content
                case 8:
                action = new ContentDeleteAction(a.toMap());
                break;*/

                /// Get content
                case 9: /// ???
                action = new GetContentAction(a.toMap());
                break;

                default: /// Unknown or unsupported content Action, ignore it
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown or unsupported Content Action received from backend. Ignoring";
                continue;
            }
            break;

            default: /// Unknown or unsupported Action, ignore it
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Error. Unknown or unsupported Action received from backend. Ignoring";
            continue;
        }

        bool ok = false;
        quint64 uid = newActions.at(i)->targetID().toULongLong(&ok, 16);
        if(!ok) continue;   /// Conversion to quint64 failed (probably an AP Action), start next loop iteration

        /// Check if target is this AP
        /// @todo Find out if AP id's are the same format as tag UID's
        if(uid == m_apID)
        {
            foreach (Action *a, m_apActions)
            {
                if(*a == *newActions.at(i))
                {
                    /// Action was already in the list, delete created action object and start next loop iteration
                    delete action;
                    continue;
                }
            }
            /// Set interface objects
//            newActions.at(i)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_server, m_disp);
            /// Action was not in the list
            m_apActions.append(newActions.takeAt(i));
        }
        else
        {
            /// No tag specific actions for this Controller type!

//            if(!m_tags.contains(uid))
//            {
//                /// New tag, add it to the tag list
//                Tag* tag = new Tag(uid, m_endpoint, m_comm);
//    //            tag->moveToThread(QThread::currentThread());
//                /// Connect deleteActionFromBackend signal
//                QObject::connect(tag, SIGNAL(deleteActionFromBackend(QString)), this, SIGNAL(actionDone(QString)));
//                m_tags.insert(uid, tag);
//            }
//            /// Add the new Action to the tag's Action list
//            /// Return value specifies if it was added successfully
//            if(m_tags.value(uid)->addNewAction(action))
//            {
//                /// Set interface objects
////                newActions.at(i)->setInterfaceObjects(m_comm, m_client, m_endpoint, m_server, m_disp);
//                // /// Move Action object to this thread
//                // /// @todo Should the Action objects be constructed here and not in the BackendRESTCommunication class when they are received from the backend. Then we wouldn't have to do this thread switching thing here.
//    //            newActions.at(i)->moveToThread(QThread::currentThread());
//                /// Action is removed from the new Actions list because all of its contents (i.e. duplicate Actions) are deleted at the end of this method
//                newActions.takeAt(i);
//            }
//            else
//            {
                delete action;
//            }
        }

    }
}

void SC1_Core::messageHandler(const MPipeMessage &receivedMsg)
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
//        else if() /// Show content
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Message received from DASH7Client interface. DirID:" << receivedMsg.DirectiveID() << " DirCMD:" << receivedMsg.DirectiveCMD();
    }
}

void SC1_Core::attElapsed()
{
    /// @todo Get data from somewhere!
    QByteArray data;
    m_commHandler->m_server->writeToISF(0xA9, 0, data);
}

void SC1_Core::actionHandler(Action *action)
{
//    if(action->isRunning()) return;
//    switch(action->type())
//    {
//        case Action::ImageChangeActionType:
//        switch(action->state())
//        {
//            case 2:
//            m_commHandler->m_display->connectCallbacks(this);
//            m_commHandler->m_comm->setFlags(0x80);
//            m_commHandler->m_comm->setFlagMask(0x80);
//            m_commHandler->m_comm->setClientResponseTimeout(100);
//            m_commHandler->m_display->uploadImage(action->targetID().toULongLong(NULL, 16), false, ((ImageChangeAction*)action)->m_imageNumber, ((ImageChangeAction*)action)->m_width,
//                                                  ((ImageChangeAction*)action)->m_height, ((ImageChangeAction*)action)->m_depth,
//                                                  (uchar)((ImageChangeAction*)action)->m_compressionType, ((ImageChangeAction*)action)->m_imageData);
//            action->setRunning(true);
//            break;

//            /// @todo Use "show screen" instead of "show image"
//            case 1:
//            m_commHandler->m_display->connectCallbacks(this);
//            m_commHandler->m_comm->setClientResponseTimeout(100);
//            m_commHandler->m_display->showImage(m_targetID.toULongLong(NULL, 16), false, m_imageNumber);
//            action->setRunning(true);
//            break;

//            case 0:
//            action->setDone();
//            break;

//            default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
//            break;
//        }
//        break;

//        case Action::ISFBWriteActionType:
//        switch(m_state)
//        {
//            case 1:
//            m_commHandler->m_comm->connectCallbacks(this);
//            m_commHandler->m_comm->setFlags(0x80);
//            m_commHandler->m_comm->setFlagMask(0x80);
//            m_commHandler->m_comm->setClientResponseTimeout(100);
//            m_commHandler->m_comm->write(action->targetID().toULongLong(NULL, 16), ((ISFBWriteAction*)action)->m_fileID, ALP::ISFB, 0, ((ISFBWriteAction*)action)->m_fileData, false);
//            action->setRunning(true);
//            break;

//            case 0:
//            action->setDone();
//            break;

//            default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
//            break;
//        }
//        break;

//        case Action::APParameterActionType:
//        break;

//        case Action::ImageUploadActionType:
//        switch(m_state)
//        {
//            case 1:
//            m_commHandler->m_display->connectCallbacks(this);
//            m_commHandler->m_comm->setFlags(0x80);
//            m_commHandler->m_comm->setFlagMask(0x80);
//            m_commHandler->m_comm->setClientResponseTimeout(100);
//            m_commHandler->m_display->uploadImage(m_targetID.toULongLong(NULL, 16), false, m_imageNumber, m_width, m_height, m_depth, (uchar)m_compressionType, m_imageData);
//            action->setRunning(true);
//            break;

//            case 0:
//            /// Action done, inform Tag object
//            Action::run();
//            break;

//            default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
//            break;
//        }
//        break;

//        case Action::FontUploadActionType:
//        switch(m_state)
//        {
//            case 1:
//            m_display->connectCallbacks(this);
//            m_comm->setFlags(0x80);
//            m_comm->setFlagMask(0x80);
//            m_comm->setClientResponseTimeout(100);
//            m_display->uploadFont(m_targetID.toULongLong(NULL, 16), false, m_fontNumber, m_fontCount, m_fontWidth, m_fontHeight, m_asciiIndexOffset, m_fontData);
//    //        m_display->uploadImage(m_targetID.toULongLong(NULL, 16), false, m_imageIndex, m_width, m_height, m_depth, (uchar)m_compressionType, m_imageData);
//            m_running = true;
//            break;

//            case 0:
//            /// Action done, inform Tag object
//            Action::run();
//            break;

//            default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
//            break;
//        }
//        break;

//        case Action::TextPlaceholderUploadActionType:
//        switch(m_state)
//        {
//            case 1:
//            m_display->connectCallbacks(this);
//            m_comm->setFlags(0x80);
//            m_comm->setFlagMask(0x80);
//            m_comm->setClientResponseTimeout(100);
//            m_display->uploadTextPlaceholder(m_targetID.toULongLong(NULL, 16), false, m_textPHNumber, m_x, m_y, m_orientation, m_fontNumber, m_maxTextLength);
//            m_running = true;
//            break;

//            case 0:
//            /// Action done, inform Tag object
//            Action::run();
//            break;

//            default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
//            break;
//        }
//        break;

//        case Action::TextUploadActionType:
//        switch(m_state)
//        {
//            case 1:
//            m_display->connectCallbacks(this);
//            m_comm->setFlags(0x80);
//            m_comm->setFlagMask(0x80);
//            m_comm->setClientResponseTimeout(100);
//            m_display->uploadText(m_targetID.toULongLong(NULL, 16), false, m_textNumber, m_textData);
//            m_running = true;
//            break;

//            case 0:
//            /// Action done, inform Tag object
//            Action::run();
//            break;

//            default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
//            break;
//        }
//        break;

//        case Action::ImagePlaceholderUploadActionType:
//        switch(m_state)
//        {
//            case 1:
//            m_display->connectCallbacks(this);
//            m_comm->setFlags(0x80);
//            m_comm->setFlagMask(0x80);
//            m_comm->setClientResponseTimeout(100);
//            m_display->uploadImagePlaceholder(m_targetID.toULongLong(NULL, 16), false, m_imagePHNumber, m_x, m_y, m_width, m_height, m_orientation);
//            m_running = true;
//            break;

//            case 0:
//            /// Action done, inform Tag object
//            Action::run();
//            break;

//            default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
//            break;
//        }
//        break;


//        case Action::ScreenUploadActionType:
//        switch(m_state)
//        {
//            case 1:
//            m_display->connectCallbacks(this);
//            m_comm->setFlags(0x80);
//            m_comm->setFlagMask(0x80);
//            m_comm->setClientResponseTimeout(100);
//            if(m_textsUsed)
//            {
//                m_display->uploadScreen(m_targetID.toULongLong(NULL, 16), false, m_screenNumber, m_layoutNumber, m_textNumber, m_imageNumbers);
//            }
//            else
//            {
//                m_display->uploadScreen(m_targetID.toULongLong(NULL, 16), false, m_screenNumber, m_layoutNumber, m_imageNumbers);
//            }
//            m_running = true;
//            break;

//            case 0:
//            /// Action done, inform Tag object
//            Action::run();
//            break;

//            default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
//            break;
//        }
//        break;

//        case Action::LayoutUploadActionType:
//        switch(m_state)
//        {
//            case 1:
//            m_display->connectCallbacks(this);
//            m_comm->setFlags(0x80);
//            m_comm->setFlagMask(0x80);
//            m_comm->setClientResponseTimeout(100);
//            m_display->uploadLayout(m_targetID.toULongLong(NULL, 16), false, m_layoutNumber, m_placeholders);
//            m_running = true;
//            break;

//            case 0:
//            /// Action done, inform Tag object
//            Action::run();
//            break;

//            default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
//            break;
//        }
//        break;

//        case Action::ContentUploadActionType:
//        switch(m_state)
//        {
//            case 1:
//            {
//                m_comm->connectCallbacks(this);
//                m_comm->setClientResponseTimeout(100);
//                /// Construct a proper Upload Data Shell command QByteArray from the Action parameters
//                QByteArray tempData;
//                tempData.reserve(m_contentData.length() + 9);   /// Does this help at all?
//                tempData.append((char)m_contentData.length());
//                tempData.append(*((quint8*)(&m_pktNum)+1));
//                tempData.append(*(quint8*)&m_pktNum);
//                tempData.append(*((quint8*)(&m_totalPktNum)+1));
//                tempData.append(*(quint8*)&m_totalPktNum);
//                tempData.append((char)m_contentType);
//                tempData.append((char)m_contentNumber);
//                tempData.append(*((quint8*)(&m_contentSerialNum)+1));
//                tempData.append(*(quint8*)&m_contentSerialNum);
//                tempData.append(m_contentData);
//                /// Bypass the DisplayDevice interface and use the BasicCommunication interface straigth
//                if(m_broadcast)
//                {
//                    m_comm->setFlags(0x00);
//                    m_comm->setFlagMask(0x00);
//                    m_comm->broadcastFastShellCommand((uchar)Client::UploadDataPort, (uchar)Client::UploadDataPort, tempData, false, true);
//                }
//                else
//                {
//                    m_comm->setFlags(0x80);
//                    m_comm->setFlagMask(0x80);
//                    m_comm->unicastFastShellCommand(m_targetID.toULongLong(NULL, 16), (uchar)Client::UploadDataPort, (uchar)Client::UploadDataPort, tempData, false, true);
//                }
//                m_running = true;
//            }
//            break;

//            case 0:
//            /// Action done, inform parent object
//            Action::run();
//            break;

//            default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
//            break;
//        }
//        break;

//        case Action::ContentDeleteActionType:
//        switch(m_state)
//        {
//            case 1:
//            m_display->connectCallbacks(this);
//            m_comm->setFlags(0x80);
//            m_comm->setFlagMask(0x80);
//            m_comm->setClientResponseTimeout(100);
//            m_display->deleteContent(m_targetID.toULongLong(NULL, 16), false, m_contentType, m_dataNumber);
//            m_running = true;
//            break;

//            case 0:
//            /// Action done, inform Tag object
//            Action::run();
//            break;

//            default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
//            break;
//        }
//        break;

//        case Action::ScreenShowActionType:
//        switch(m_state)
//        {
//            case 1:
//            m_comm->setFlags(0x80);
//            m_comm->setFlagMask(0x80);
//            m_display->connectCallbacks(this);
//            m_comm->setClientResponseTimeout(100);
//            m_display->showScreen(m_targetID.toULongLong(NULL, 16), false, m_screenNumber);
//            m_running = true;
//            break;

//            case 0:
//            /// Action done, inform Tag object
//            Action::run();
//            break;

//            default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
//            break;
//        }
//        break;

//        case Action::GetContentActionType:
//        switch(action->state())
//        {
//            case 2:
//            emit getContent(m_commHandler->m_apID);
//            action->setRunning(true);
//            break;

//            case 1:
//            m_comm->setFlags(0x80);
//            m_comm->setFlagMask(0x80);
//            m_display->connectCallbacks(this);
//            m_comm->setClientResponseTimeout(100);
//            m_display->showScreen(m_targetID.toULongLong(NULL, 16), false, m_screenNumber);
//            m_running = true;
//            break;

//            case 0:
//            /// Action done, inform Tag object
//            Action::run();
//            break;

//            default:
//            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
//            break;
//        }
//        break;

//        default:
//        break;
//    }
}
