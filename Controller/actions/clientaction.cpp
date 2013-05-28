/// ======================================================================
///
/// Copyright (C) 2013, Agaidi Oy
/// All Rights Reserved
///
/// =======================================================================
///
/// @file       clientaction.cpp
/// @author     Matti Nordström / AGAIDI Oy
/// @version    V1.1
/// @date       22 May 2013
/// @brief      ClientAction base class
/// @ingroup    Action
///
/// =======================================================================

#include "clientaction.h"


ClientAction::ClientAction(const QMap<QString, QVariant> &actionData) : Action(actionData)
{
    m_targetId = actionData.value("TargetDeviceID").toString();
}

ClientAction::ClientAction(const QString &actionId, Action::Type actionType, const QString &apId) : Action(actionId, actionType, apId)
{
    m_useSyncTrain    = false;
    m_syncTrainLength = 0;
    m_targetId        = "";
}

ClientAction::ClientAction(const QString &actionId, Action::Type actionType, const QString &apId, const QString &targetId, bool useSyncTrain, quint16 syncTrainLength)
    : Action(actionId, actionType, apId)
{
    m_useSyncTrain    = useSyncTrain;
    m_syncTrainLength = syncTrainLength;
    m_targetId        = targetId;
}

QVariantMap ClientAction::toMap() const
{
    QVariantMap map = Action::toMap();
    map.insert("TargetDeviceID", m_targetId);
    return map;
}
