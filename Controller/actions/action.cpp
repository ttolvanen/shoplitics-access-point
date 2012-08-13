#include "action.h"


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
}

Action::Action(bool local, quint64 apID, const QString &actionID, const QString &targetID, ActionType actionType)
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
}

Action::Action(bool local, quint64 apID, const QString &actionID, ActionType actionType)
{
    m_local     = local;
    m_apID      = apID;
    m_actionID  = actionID;
//    m_targetID  = targetID;
    m_type      = actionType;
    m_done      = false;
    m_waitingForResponse   = false;
    m_broadcast = true;
    m_running   = false;
    m_actionTimer.setSingleShot(true);
    m_actionTimer.setInterval(ACTION_TIMEOUT);
    QObject::connect(&m_actionTimer, SIGNAL(timeout()), this, SLOT(actionTimeout()));
}

Action::Action(const QMap<QString, QVariant> &action)
{
    m_apID      = action.value("AccessPoint").toULongLong();
    m_actionID  = action.value("ActionSerialNumber").toString();
    m_targetID  = action.value("TargetDeviceID").toString();
    m_type      = (ActionType)action.value("ActionType").toInt();
    m_done      = false;
    m_waitingForResponse   = false;
    m_local     = false;
    m_broadcast = false;
    m_running   = false;
    m_actionTimer.setSingleShot(true);
    m_actionTimer.setInterval(ACTION_TIMEOUT);
    QObject::connect(&m_actionTimer, SIGNAL(timeout()), this, SLOT(actionTimeout()));
}


Action::Action(const Action &action)
{
    this->m_actionID = action.m_actionID;

    this->m_actionTimer.setInterval(action.m_actionTimer.interval());
    this->m_actionTimer.setSingleShot(action.m_actionTimer.isSingleShot());

    this->m_apID = action.m_apID;
    this->m_broadcast = action.m_broadcast;
    this->m_done = action.m_done;
    this->m_local = action.m_local;
    this->m_waitingForResponse = action.m_waitingForResponse;
    this->m_state = action.m_state;
    this->m_targetID = action.m_targetID;
    this->m_type = action.m_type;
}

ISFBAction::ISFBAction(bool local, quint64 apID, const QString &actionID, const QString &targetID, const QMap<quint8, QByteArray> &data, quint8 isfbActionType)
    : Action(local, apID, actionID, targetID, Action::ISFBActionType)
{
//    m_fileID   = fileID;
//    m_writeData = data;
    m_isfbActionType = isfbActionType;
    m_data           = data;
    m_state          = 1;
}

ISFBAction::ISFBAction(bool local, quint64 apID, const QString &actionID, const QMap<quint8, QByteArray> &data, quint8 isfbActionType)
    : Action(local, apID, actionID, Action::ISFBActionType)
{
    m_isfbActionType = isfbActionType;
    m_data           = data;
    m_state          = 1;
}

ISFBAction::ISFBAction(const QMap<QString, QVariant> &action) : Action(action)
{
//    m_fileID   = action["ISFBNumber"].toUInt();
//    m_writeData = QByteArray::fromBase64(action["ISFBData"].toByteArray());
    m_state    = 1;
}

void ISFBAction::basicCommunicationWriteResult(qulonglong tagID, char rssi, uchar fileID, int errorValue)
{
    m_actionTimer.stop();
    /// @todo Do something with the RSSI value
    m_comm->disconnectCallbacks(this);
    m_waitingForResponse = false;
    if(tagID == m_targetID.toULongLong(NULL, 16) && fileID == m_data.begin().key())
    {
        if((ALP::FileError)errorValue == ALP::FileError_NoError)
        {
            /// Remove the data we just wrote
            m_data.take(m_data.begin().key());
            /// If there is no more data to write we are done
            if(m_data.isEmpty())
            {
                this->stateDone();
            }
            else
            {
                /// There are still more data to write
                this->run();
            }
        }
    }
}

void ISFBAction::basicCommunicationReadResult(qulonglong tagID, char rssi, uchar fileID, uchar offset, const QByteArray &data)
{
//    m_actionTimer.stop();
//    /// @todo Do something with the RSSI value
//    m_comm->disconnectCallbacks(this);
//    m_running = false;
//    if(tagID == m_targetID.toULongLong(NULL, 16) && fileID == m_fileID)
//    {
//        if((ALP::FileError)errorValue == ALP::FileError_NoError)
//        {
//            this->stateDone();
//        }
//    }
}

void ISFBAction::run()
{
    if(m_waitingForResponse) return;
    switch(m_state)
    {
        case 1:
        if(m_remote)
        {
            m_comm->connectCallbacks(this);
            m_comm->setFlags(0x80);
            m_comm->setFlagMask(0x80);
            m_comm->setClientResponseTimeout(100);
            /// @todo check m_broadcast!
            /// Check if we need to send a synctrain
            if(m_syncTrain && !m_running)
            {
                m_comm->setClientResponseTimeout(2500);
                if(m_isfbActionType == 1)
                {
                    m_comm->write(m_targetID.toULongLong(NULL, 16), m_data.begin().key(), ALP::ISFB, 0, m_data.begin().value(), true);
                }
                else
                {
                    m_comm->read(m_targetID.toULongLong(NULL, 16), m_data.begin().key(), ALP::ISFB, 0, 256, true);
                }
            }
            else
            {
                m_comm->setClientResponseTimeout(100);
                if(m_isfbActionType == 1)
                {
                    m_comm->write(m_targetID.toULongLong(NULL, 16), m_data.begin().key(), ALP::ISFB, 0, m_data.begin().value(), false);
                }
                else
                {
                    m_comm->read(m_targetID.toULongLong(NULL, 16), m_data.begin().key(), ALP::ISFB, 0, 256, false);
                }
            }

            m_waitingForResponse = true;
//            m_running = true;
            m_actionTimer.start(ACTION_TIMEOUT);
        }
        else
        {
            m_actionTimer.start(ACTION_TIMEOUT);
            m_waitingForResponse = true;

            if(m_isfbActionType == 1)
            {
                while(!m_data.isEmpty())
                {
                    /// write data
                    if(m_server->writeToISF(m_data.begin().key(), 0, m_data.begin().value()))
                    {
                        /// remove written data from the list
                        m_data.take(m_data.begin().key());
                    }
                }
            }
            else
            {
                QMap<quint8, QByteArray>::Iterator ite = m_data.begin();
                QByteArray temp;
                while(ite != m_data.end())
                {
                    /// read data
                    if(m_server->readFromISF(ite.key(), 0, 0, temp))
                    {
                        /// store read data into m_data
                        ite.value() == temp;
                        ite++;
                    }
                }
                /// @todo emit callback
            }

            m_actionTimer.stop();
            this->stateDone();
        }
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
