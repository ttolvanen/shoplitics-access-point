#include "apaction.h"

ApAction::ApAction(const QMap<QString, QVariant> &actionData) : Action(actionData) {}

ResetApAction::ResetApAction(const QMap<QString, QVariant> &actionData) : ApAction(actionData)
{
    m_state = Done; /// We set the state to done as a default because this is just a dummy Action and should not actually be "run" at all. The actual resetting is done elsewhere.
}

void ResetApAction::run()
{
    /// This is only done as a precaution.
    m_state = Done;
    emit actionStopped(this);
}



GetContent::GetContent(const QMap<QString, QVariant> &actionData, quint16 latestContentNum) : ApAction(actionData)
{
    m_latestContentNum = latestContentNum;
    m_phase = 1;
}

void GetContent::run()
{
    if(m_state == Undone || m_state == Paused)
    {
        switch(m_phase)
        {
            case 1:
                /// @todo Start the timer!
                if(m_backend->getContent(m_latestContentNum))
                {
                    m_state = Running;
                }
                else
                {
                    if(actionFailed("Could not make a getContent request"))
                    {
                        actionPaused();
                    }
                }

            case 0:
                m_state = Done;
                emit actionStopped(this);
            break;
        }
    }
}

void GetContent::contentReceived()
{
    if(m_state == Running)
    {
        m_state = Paused;
        phaseDone();
        run();
    }
}
