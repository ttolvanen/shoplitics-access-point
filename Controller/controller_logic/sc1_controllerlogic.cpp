#include "sc1_controllerlogic.h"

ControllerLogic::ControllerLogic(ClientCommunicationHandler *commHandler) :
    QObject(commHandler)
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
    /// Check if this was a TX Done message
    else if(receivedMsg.DirectiveID() == ALP::DirID_Agaidi && receivedMsg.DirectiveCMD() == ALP::DirCMD_TXDone)
    {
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
    /// @todo Make this method accessable through the D-BUS!
//    m_commHandler->m_server->writeData();
}
