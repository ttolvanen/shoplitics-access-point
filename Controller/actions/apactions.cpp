/// ======================================================================
///
/// Copyright (C) 2013, Agaidi Oy
/// All Rights Reserved
///
/// =======================================================================
///
/// @file       apactions.cpp
/// @author     Matti Nordström / AGAIDI Oy
/// @version    V1.1
/// @date       30 April 2013
/// @brief      AP Action base class & subclasses
/// @ingroup    Action
///
/// =======================================================================

#include "apactions.h"

ApAction::ApAction(const QMap<QString, QVariant> &actionData) : Action(actionData) {}

ResetApAction::ResetApAction(const QMap<QString, QVariant> &actionData) : ApAction(actionData)
{
    m_state = Done; /// We set the state to done as a default because this is just a dummy Action and should not actually be "run" at all. The actual resetting is done elsewhere (Core).
}

void ResetApAction::run()
{
    /// This is only done as a precaution.
    m_state = Done;
    emit actionStopped(this);
}



GetContentAction::GetContentAction(const QMap<QString, QVariant> &actionData, quint16 latestContentNum) : ApAction(actionData)
{
    m_latestContentNum = latestContentNum;
    m_phase = 1;
}

void GetContentAction::run()
{
    if(m_state == Undone || m_state == Paused)
    {
        switch(m_phase)
        {
            case 1:
                if(m_backend->getContent(m_latestContentNum))
                {
                    m_state = Running;
                    m_actionTimer->start();
                }
                else
                {
                    if(actionFailed("GetContentAction: Could not make a getContent request"))
                    {
                        emit actionPaused(this);
                    }
                }
            break;

            case 0:
                m_state = Done;
                emit actionStopped(this);
            break;
        }
    }
}

void GetContentAction::contentReceived()
{
    if(m_state == Running)
    {
        m_actionTimer->stop();
        m_state = Paused;
        phaseDone();
        run();
    }
}



GetParametersAction::GetParametersAction(const QMap<QString, QVariant> &actionData) : ApAction(actionData)
{
    m_phase = 1;
}

void GetParametersAction::run()
{
    if(m_state == Undone || m_state == Paused)
    {
        switch(m_phase)
        {
            case 1:
                /// @todo Start the timer!
                if(m_backend->getAp())
                {
                    m_state = Running;
                    m_actionTimer->start();
                }
                else
                {
                    if(actionFailed("GetParametersAction: Could not make a getAp request"))
                    {
                        emit actionPaused(this);
                    }
                }
            break;

            case 0:
                m_state = Done;
                emit actionStopped(this);
            break;
        }
    }
}

void GetParametersAction::parametersReceived()
{
    if(m_state == Running)
    {
        m_actionTimer->stop();
        m_state = Paused;
        phaseDone();
        run();
    }
}
