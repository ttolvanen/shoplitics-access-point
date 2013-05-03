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

Action::Action(const QString &actionId, Action::Type actionType)
{
    m_state          = Undone;
    m_failureCounter = 0;
    m_maxFailCount   = 5;
    m_actionId       = actionId;
    m_actionType     = actionType;
}

Action::Action(const QMap<QString, QVariant> &actionData)
{
    if(actionData.contains("ActionState"))
    {
        m_state = (Action::State)actionData.value("ActionState").toInt();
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
}

QVariantMap Action::toMap() const
{
    QVariantMap map;
    map.insert("ActionState", m_state);
    map.insert("ActionPhase", m_phase);
    map.insert("ActionSerialNumber", m_actionId);
    map.insert("ActionType", m_actionType);
    map.insert("AccessPoint", m_apId);
    return map;
}

//void Action::run()
//{
    //m_state = State::Done;
    //emit logEvent(Client::NormalEvent, "Action done", "ID " + m_actionId);
    //emit actionStopped(m_actionId);
//} 


void Action::actionFailed(const QString &failureReason)
{
    emit logEvent(Client::ErrorEvent, "Action failed", failureReason);
    if(++m_failureCounter >= m_maxFailCount)
    {
        m_state = State::Failed;
        emit actionStopped(m_actionId);
    }
}

void Action::actionTimeout()
{
    actionFailed("Action timeout");
}

