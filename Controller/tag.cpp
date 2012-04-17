#include "tag.h"

Tag::Tag(quint64 uid, com::agaidi::DASH7Endpoint *endpoint, com::agaidi::BasicCommunication *comm)
{
    m_uid = uid;
    m_endpoint = endpoint;
    m_comm = comm;
}


bool Tag::addNewAction(Action *action)
{
    /// Check if the target ID matches
    if(action->targetID().toULongLong(NULL, 16) != m_uid)
    {
        return false;
    }

    foreach (Action *a, m_actionQueue)
    {
        if(*a == *action)
        {
            /// Action was already in the list, return false
            return false;
        }
    }

    /// Connect actionDone signal
    QObject::connect(action, SIGNAL(actionDone(QString)), this, SLOT(actionDone(QString)));
    /// All ok, add new Action to list
    m_actionQueue.append(action);
    return true;
}



void Tag::actionDone(const QString &actionID)
{
    emit deleteActionFromBackend(actionID);
    this->actionHandler();
}

void Tag::actionHandler()
{
    foreach (Action *a, m_actionQueue)
    {
        /// @todo Should the undone actions be stored in another queue?
        /// Get the next undone action
        if(!a->isDone())
        {
            /// @todo These should probably be done automatically in the Client?
            m_comm->setFlags(0x80);
            m_comm->setFlagMask(0x80);
            /// Run the action
            a->run();
            return;
        }
    }
    /// All actions done, send endpacket!
    /// @todo Connect callback(?)
    m_comm->setFlags(0x00);
    m_comm->setFlagMask(0x00);
    m_endpoint->endPacket(m_uid, false);
}

bool Tag::removeDoneAction(QString actionID)
{
    if(m_actionQueue.isEmpty()) return true; /// or false?
    else
    {
        /// Find the right Action object in the queue
        for(int i = 0; i < m_actionQueue.count(); i++)
        {
            if(m_actionQueue.at(i)->actionID() == actionID)
            {
                /// Action found, check if it is actually done (should always be?), then remove & delete it
                if(m_actionQueue.at(i)->isDone())
                {
                    delete m_actionQueue.takeAt(i);
                    return true;
                }
                else
                {
                    qDebug() << "Tried to remove Action that was not done!";
                    return false;
                }
            }
        }
    }
    /// Action not found
    return false;
}
