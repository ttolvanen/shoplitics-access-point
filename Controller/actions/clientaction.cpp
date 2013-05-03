#include "clientaction.h"


ClientAction::ClientAction(const QMap<QString, QVariant> &actionData) : Action(actionData)
{
    m_targetId = actionData.value("TargetDeviceID").toString();
}

QVariantMap ClientAction::toMap() const
{
    QVariantMap map = Action::toMap();
    map.insert("TargetDeviceID", m_targetId);
    return map;
}
