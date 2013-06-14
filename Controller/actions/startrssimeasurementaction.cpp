/// ======================================================================
///
/// Copyright (C) 2013, Agaidi Oy
/// All Rights Reserved
///
/// =======================================================================
///
/// @file       startrssimeasurementaction.cpp
/// @author     Matti Nordström / AGAIDI Oy
/// @version    V1.0
/// @date       14 Jun 2013
/// @brief      Action(s) used to send a
///             MPipe_Agaidi_StartB2BRssiMeasurement message to the GW
/// @ingroup    Action
///
/// =======================================================================


#include "startrssimeasurementaction.h"


StartRssiMeasurementAction::StartRssiMeasurementAction(const QMap<QString, QVariant> &actionData)
    : ClientAction(actionData)
{
    m_phase = 1;

    m_message = NULL;
    /// Check if all the parameters are present in the map (should always be!)
    if(!actionData.contains("B2BTime") || !actionData.contains("B2ATime") || !actionData.contains("Transmissions")
            || !actionData.contains("B2BChannel") || !actionData.contains("B2AChannel"))
    {
        return;
    }

    quint16 b2bTime, b2aTime = 0;
    quint8 transmissions, b2bChan, b2aChan = 0;

    /// Parse parameters
    b2bTime         = actionData.value("B2BTime").toUInt();
    b2aTime         = actionData.value("B2ATime").toUInt();
    transmissions   = actionData.value("Transmissions").toUInt();
    b2bChan         = actionData.value("B2BChannel").toUInt();
    b2aChan         = actionData.value("B2AChannel").toUInt();

//    m_measureTimer = new QTimer(this);
//    m_measureTimer->setInterval(b2bTime + b2aTime + 600);   ///< @todo Change the hardcoded 600 to a proper flood length value
//    QObject::connect(m_measureTimer, SIGNAL(timeout()), this, SLOT(measurementEnded()));
//    m_measureTimer->setSingleShot(true);

    m_message = new MPipe_Agaidi_StartB2BRssiMeasurement(b2bTime, b2aTime, transmissions, b2bChan, b2aChan, true);
}


StartRssiMeasurementAction::StartRssiMeasurementAction(const QString &id, quint16 b2bTime, quint16 b2aTime, quint8 transmissions, quint8 b2bChannel, quint8 b2aChannel, const QString &apID)
    : ClientAction(id, Action::StartRssiMeasurementActionType, apID)
{
    m_phase = 1;
//    m_measureTimer = new QTimer(this);
//    m_measureTimer->setInterval(b2bTime + b2aTime + 600);   ///< @todo Change the hardcoded 600 to a proper flood length value
//    QObject::connect(m_measureTimer, SIGNAL(timeout()), this, SLOT(measurementEnded()));
//    m_measureTimer->setSingleShot(true);
    m_message = new MPipe_Agaidi_StartB2BRssiMeasurement(b2bTime, b2aTime, transmissions, b2bChannel, b2aChannel, true);
}

StartRssiMeasurementAction::~StartRssiMeasurementAction()
{
    delete m_message;
}

void StartRssiMeasurementAction::run()
{
    if(m_state == Undone || m_state == Paused)
    {
        switch(m_phase)
        {
            case 1:
            {
                if(m_message == NULL)
                {
                    actionFailed("StartRssiMeasurementAction Error. Incorrect parameters received from backend", true);
                }
                bool reserved = false;
                m_client->reserveMPipe(this, 1000, reserved);
                if(reserved)
                {
                    m_client->sendMessage(this, *m_message);
                    m_state = Running;
                    m_actionTimer->start();
                }
            }
            break;

            case 0:
                m_state = Done;
                emit actionStopped(this);
            break;

            default:
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zz") << ":" << "ERROR. StartRssiMeasurementAction is in an unknown phase!";
                actionFailed("StartRssiMeasurementAction is in an unknown phase!", true);
            break;
        }
    }
}

void StartRssiMeasurementAction::errorHandler(Client::ErrorCode errorCode)
{
    if(errorCode == Client::Timeout)
    {
        m_actionTimer->stop();
        this->actionTimeout();
    }
    else
    {
        m_client->releaseMPipe(this);
        actionFailed("StartRssiMeasurementAction failed. Client Error code: " + QString::number(errorCode));
    }
}

void StartRssiMeasurementAction::actionTimeout()
{
    m_client->releaseMPipe(this);
    Action::actionTimeout();
}

void StartRssiMeasurementAction::messageHandler(const MPipeMessage &receivedMsg)
{
    /// Check if we are interested in this message
    /// @todo Do we need a separate "Response" version of this message class?
    if(receivedMsg.directiveId() == ALP::DirID_Agaidi)
    {
        if((receivedMsg.directiveCmd() & 0x3F) == ALP::DirCMD_ApplicationCommand)
        {
            /// @todo Check applicationCommand type
            /// @todo Check if response OK
            m_actionTimer->stop();
            m_client->releaseMPipe(this);
            phaseDone();
            pauseAction();
//            /// Measuring started
//            m_measureTimer->start();
        }
    }
}

//void StartRssiMeasurementAction::measurementEnded()
//{
//    phaseDone();
//    pauseAction();
//}
