#include "action.h"

#define ACTION_TIMEOUT 5000

Action::Action()
{
    m_done      = false;
    m_running   = false;
    m_local     = false;
    m_type      = InvalidType;
    m_broadcast = false;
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
    m_running   = false;
    m_broadcast = false;
    m_actionTimer.setSingleShot(true);
    m_actionTimer.setInterval(ACTION_TIMEOUT);
    QObject::connect(&m_actionTimer, SIGNAL(timeout()), this, SLOT(actionTimeout()));
}

Action::Action(const QMap<QString, QVariant> &action)
{
    m_apID      = action.value("AccessPoint").toULongLong();
    m_actionID  = action.value("ActionID").toString();
    m_targetID  = action.value("TargetDeviceID").toString();
    m_type      = (ActionType)action.value("ActionType").toInt();
    m_done      = false;
    m_running   = false;
    m_local     = false;
    m_broadcast = false;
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
    this->m_running = action.m_running;
    this->m_state = action.m_state;
    this->m_targetID = action.m_targetID;
    this->m_type = action.m_type;
}

ISFBAction::ISFBAction(bool local, const QString &targetID, ActionType actionType, quint8 fileID, const QByteArray &data, quint64 apID, const QString &actionID)
    : Action(local, apID, actionID, targetID, actionType)
{
    m_fileID   = fileID;
//    m_writeData = data;
    m_state    = 1;
}

ISFBAction::ISFBAction(const QMap<QString, QVariant> &action) : Action(action)
{
    m_fileID   = action["ISFBNumber"].toUInt();
//    m_writeData = QByteArray::fromBase64(action["ISFBData"].toByteArray());
    m_state    = 1;
}

void ISFBAction::basicCommunicationWriteResult(qulonglong tagID, char rssi, uchar fileID, int errorValue)
{
    m_actionTimer.stop();
    /// @todo Do something with the RSSI value
    m_comm->disconnectCallbacks(this);
    m_running = false;
    if(tagID == m_targetID.toULongLong(NULL, 16) && fileID == m_fileID)
    {
        if((ALP::FileError)errorValue == ALP::FileError_NoError)
        {
            this->stateDone();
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
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_comm->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
//        m_comm->write(m_targetID.toULongLong(NULL, 16), m_fileID, ALP::ISFB, 0, m_fileData, false);
        m_running = true;
        m_actionTimer.start();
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
