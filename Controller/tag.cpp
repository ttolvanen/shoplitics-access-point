#include "tag.h"

Tag::Tag(const QString &uid) : m_lastSeen(QDateTime::currentDateTimeUtc())
{
    m_uid = uid;
    /// @note These default values are for testing
    m_voltageBase   = 4.0 / 0xFF;
    m_displayHeight = 1280;
    m_displayWidth  = 1024;
}


SCTag::SCTag(const QString &uid) : Tag(uid)
{
    m_currentRevNum = 0;
    m_currentLocation = 0;
    m_currentScreen = 0;
}

SCTag::SCTag(const QString &uid, int revNum, int location, int screen) : Tag(uid)
{
    m_currentRevNum = revNum;
    m_currentLocation = location;
    m_currentScreen = screen;
}


ESTag::ESTag(const QString &uid) : Tag(uid)
{
    m_currentAction = NULL;
}

bool ESTag::addNewAction(ClientAction *action)
{
    /// Check if the target ID matches
    if(action->targetId() != m_uid)
    {
        /// Action is not for this tag!
        return false;
    }

    if(!this->hasAction(action->actionId()))
    {
        /// Connect actionDone signal
        QObject::connect(action, SIGNAL(actionDone(QString, bool)), this, SLOT(actionDone(QString, bool)));
        /// Connect uploadRSSI signal
        QObject::connect(action, SIGNAL(uploadRSSI(qint8)), this, SLOT(newRawTagStatus(qint8)));
        /// Connect uploadRawStatus signal
        QObject::connect(action, SIGNAL(uploadRawStatus(qint8,qint16)), this, SLOT(newRawTagStatus(qint8,qint16)));
        /// Connect actionFailed signal
        QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(actionFailed(QString,bool,QString,QString)));

        /// All ok, add new Action to list
        m_actionQueue.insert(action->actionId(), action);
        return true;
    }
    else return false;
}

bool ESTag::addNewPriorityAction(ClientAction *action)
{
    /// Check if the target ID matches
    if(action->targetId() != m_uid)
    {
        /// Action is not for this tag!
        return false;
    }
    /// Check if we already have this Action in the queue
    if(!this->hasAction(action->actionId()))
    {
        /// Connect actionDone signal
        QObject::connect(action, SIGNAL(actionDone(QString, bool)), this, SLOT(actionDone(QString, bool)));
        /// Connect uploadRSSI signal
        QObject::connect(action, SIGNAL(uploadRSSI(qint8)), this, SLOT(newRawTagStatus(qint8)));
        /// Connect uploadRawStatus signal
        QObject::connect(action, SIGNAL(uploadRawStatus(qint8,qint16)), this, SLOT(newRawTagStatus(qint8,qint16)));
        /// Connect actionFailed signal
        QObject::connect(action, SIGNAL(actionFailed(QString,bool,QString,QString)), this, SLOT(actionFailed(QString,bool,QString,QString)));

        m_priorityActionQueue.append(action);
        return true;
    }
    else return false;
}


/// @todo Should we have a separate hasAction method for priorityqueue?
bool ESTag::hasAction(const QString &actionID)
{
    foreach (Action *a, m_priorityActionQueue)
    {
        if(a->actionId() == actionID)
        {
            /// Action was already in the list, return true
            return true;
        }
    }

    foreach (Action *a, m_actionQueue)
    {
        if(a->actionId() == actionID)
        {
            /// Action was already in the list, return true
            return true;
        }
    }
    return false;
}

void ESTag::actionDone(const QString &actionID, bool local)
{
    /// Reset m_currentAction pointer
    m_currentAction = NULL;
    /// Local Actions should be deleted immediately
    if(local)
    {
        emit releaseCore(m_uid);
        this->removeDoneAction(actionID);
    }
    else
    {
        emit releaseCore(m_uid);
        emit deleteActionFromBackend(actionID);
    }
}

void ESTag::actionFailed(const QString &actionID, bool local, const QString &failMessage, const QString &actionDetails)
{
    //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "An action has failed!";
    m_currentAction = NULL;
    emit releaseCore(m_uid);

    if(local)
    {
        emit tagEvent(m_uid, Client::ErrorEvent, "Action created in AP failed:" + failMessage, actionDetails);
    }
    else
    {
        emit tagEvent(m_uid, Client::ErrorEvent, "Action " + actionID + "failed:" + failMessage, actionDetails);
    }
}

bool ESTag::hasUndoneActions() const
{
    /// Check if there already is a running Action
    if(m_currentAction != NULL)
    {
        return true;
    }

    foreach (Action *a, m_priorityActionQueue)
    {
        if(!a->isDone())
        {
            return true;
        }
    }

    foreach (Action *a, m_actionQueue)
    {
        if(!a->isDone())
        {
            return true;
        }
    }
    return false;
}

void ESTag::actionHandler()
{
    /// Check if there already is a running Action
    /// @note this might cause problems in other cases than ES(?)
    if(m_currentAction == NULL)
    {
        /// First we check the priorityqueue
        foreach (Action *a, m_priorityActionQueue)
        {
            /// @todo Should the undone actions be stored in another queue?
            /// Get the next undone action
            if(!a->isDone())
            {
                /// Set the m_currentAction pointer
                m_currentAction = a;
                /// Run the action
                a->run();
                return;
            }
        }

        /// Check if there are any undone Actions
        foreach (Action *a, m_actionQueue)
        {
            /// @todo Should the undone actions be stored in another queue?
            /// Get the next undone action
            if(!a->isDone())
            {
                /// Set the m_currentAction pointer
                m_currentAction = a;
                /// Run the action
                a->run();
                return;
            }
        }
    }
}

bool ESTag::removeDoneAction(const QString &actionID)
{
    bool retval = false;
    /// Find the right Action object in the queue
    foreach(Action *a, m_actionQueue)
    {
        if(a->actionId() == actionID)
        {
            /// Action found, check if it is actually done (should always be?), then remove & delete it
            if(a->isDone())
            {
                /// Can't remove stuff from the QMap inside the foreach-loop
                retval = true;
                break;
            }
            else
            {
                //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tried to delete an Action that was not done!";
                retval = false;
                break;
            }
        }
    }

    /// Check if the action was found and it was done
    if(retval)
    {
        delete m_actionQueue.take(actionID);
        /// Action was found, we can return
        return retval;
    }
    int i = 0;
    /// Action was not in the normal actionqueue, check priorityqueue
    for(; i<m_priorityActionQueue.length(); i++)
    {
        if(m_priorityActionQueue.at(i)->actionId() == actionID)
        {
            /// Action found, check if it is actually done (should always be?), then remove & delete it
            if(m_priorityActionQueue.at(i)->isDone())
            {
                /// Can't remove stuff from the QList inside the foreach-loop
                retval = true;
                break;
            }
            else
            {
                //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Tried to delete an Action that was not done!";
                retval = false;
                break;
            }
        }
    }

    /// Check if the action was found and it was done
    if(retval)
    {
        delete m_priorityActionQueue.takeAt(i);
    }

    return retval;
}

void ESTag::newRawTagStatus(qint8 rssi, qint16 rawVoltage)
{
    /// Check if we got just the rssi value
    if(rawVoltage < 0)
    {
        emit updateTagRSSI(m_uid, rssi);
    }
    else
    {
        emit updateTagStatus(m_uid, rssi, m_voltageBase * rawVoltage);
    }
}
