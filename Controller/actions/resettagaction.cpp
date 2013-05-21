#include "resettagaction.h"

ResetTagAction::ResetTagAction(const QMap<QString, QVariant> &actionData) : ClientAction(actionData)
{
    m_resetCount = 0;
}


QString ResetTagAction::vid()
{
    QString vid = m_targetId;
    if(vid.length() > 4) vid = vid.left(2) + vid.right(2);
    else while(vid.length() < 4) vid.prepend('0');
    return vid;
}

void ResetTagAction::setDone()
{
    m_state = Done;
    emit actionStopped(this);
}
