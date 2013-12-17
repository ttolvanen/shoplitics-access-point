/// ======================================================================
///
/// Copyright (C) 2013, Agaidi Oy
/// All Rights Reserved
///
/// =======================================================================
///
/// @file       action.cpp
/// @author     Matti Nordström / AGAIDI Oy
/// @version    V1.1
/// @date       30 April 2013
/// @brief      Action base class
/// @ingroup    Action
///
/// =======================================================================

#include "action.h"

Action::Action(const QString &actionId, Action::Type actionType, const QString &apId)
{
    m_state          = Undone;
    m_failureCounter = 0;
    m_maxFailCount   = 5;
    m_actionId       = actionId;
    m_actionType     = actionType;
    m_apId           = apId;
    m_local          = true;
    m_actionTimer    = new QTimer(this);
    m_actionTimer->setSingleShot(true);
    m_actionTimer->setInterval(DEFAULT_ACTION_TIMEOUT);
    QObject::connect(m_actionTimer, SIGNAL(timeout()), this, SLOT(actionTimeout()));
}

Action::Action(const QMap<QString, QVariant> &actionData)
{
    if(actionData.contains("ActionState"))
    {
        m_state = (Action::State)actionData.value("ActionState").toInt();
        /// Parse "Running" state as "Paused"
        if(m_state == Running) m_state = Paused;
    }
    else
    {
        m_state = Undone;
    }

    if(actionData.contains("ActionPhase"))
    {
        m_phase = actionData.value("ActionPhase").toInt();
    }
    else
    {
        m_phase = 0;
    }

    m_failureCounter = 0;
    m_maxFailCount   = 5;
    m_actionId       = actionData.value("ActionSerialNumber").toString();
    m_actionType     = (Action::Type)actionData.value("ActionType").toInt();
    m_apId           = actionData.value("AccessPoint").toString();
    m_local          = false;
    m_actionTimer    = new QTimer(this);
    m_actionTimer->setSingleShot(true);
    int tempTimeout  = actionData.value("ActionTimeout").toInt();
    if(tempTimeout <= 0) tempTimeout = DEFAULT_ACTION_TIMEOUT;  ///< Check if there was a (proper) value. If not, use default.
    m_actionTimer->setInterval(tempTimeout);
    QObject::connect(m_actionTimer, SIGNAL(timeout()), this, SLOT(actionTimeout()));
}

QVariantMap Action::toMap() const
{
    QVariantMap map;
    /// Don't save Running state, save Paused instead
    if(m_state == Running) map.insert("ActionState", Paused);
    else                   map.insert("ActionState", m_state);
    map.insert("ActionPhase", m_phase);
    map.insert("ActionSerialNumber", m_actionId);
    map.insert("ActionType", m_actionType);
    map.insert("AccessPoint", m_apId);
    map.insert("ActionTimeout", m_actionTimer->interval());
    return map;
}

//void Action::run()
//{
    //m_state = State::Done;
    //emit logEvent(Client::NormalEvent, "Action done", "ID " + m_actionId);
    //emit actionStopped(m_actionId);
//} 


bool Action::actionFailed(const QString &failureReason, bool overrideCounter)
{
    if(overrideCounter || ++m_failureCounter >= m_maxFailCount)
    {
        emit logEvent(Client::ErrorEvent, "Action " + m_actionId + " failed", failureReason);
        m_state = Failed;
        emit actionStopped(this);
        return false;
    }
    m_state = Paused;
    return true;
}

void Action::actionTimeout()
{
    if(actionFailed("Action timeout"))
    {
        pauseAction();
    }
}
void Action::error(Client::ErrorCode errorCode)
{
    m_actionTimer->stop();
    ///@todo Add a disconnectCallbacks-method to BasicCommunication?

#ifdef USE_UI
    emit rawOutput("Action error: BasicCommunication Error code: " + QString::number(errorCode));
#else
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "BasicCommunication Error code:" << errorCode;
#endif

    if(actionFailed("BasicCommunication error. Error code: " + QString::number(errorCode, 16)))
    {
        pauseAction();
    }
}

