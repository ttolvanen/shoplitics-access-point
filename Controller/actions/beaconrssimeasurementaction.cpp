/// ======================================================================
///
/// Copyright (C) 2013, Agaidi Oy
/// All Rights Reserved
///
/// =======================================================================
///
/// @file       beaconrssimeasurementaction.cpp
/// @author     Matti Nordström / AGAIDI Oy
/// @version    V1.0
/// @date       14 Jun 2013
/// @brief      Action(s) used to send a
///             MPipe_Agaidi_StartB2BRssiMeasurement message to the GW
/// @ingroup    Action
///
/// =======================================================================


#include "beaconrssimeasurementaction.h"


BeaconRssiMeasurementAction::BeaconRssiMeasurementAction(const QMap<QString, QVariant> &actionData)
    : ClientAction(actionData)
{
    m_phase = 1;

    m_message = NULL;
    /// Check if all the parameters are present in the map (should always be!)
    if(!actionData.contains("BeaconToBeaconTime") || !actionData.contains("BeaconToAccesspointTime") || !actionData.contains("Transmissions")
            || !actionData.contains("BeaconToBeaconChannel") || !actionData.contains("BeaconToAccesspointChannel"))
    {
        return;
    }

    quint16 b2bTime, b2aTime = 0;
    quint8 transmissions, b2bChan, b2aChan = 0;

    /// Parse parameters
    b2bTime         = actionData.value("BeaconToBeaconTime").toUInt();
    b2aTime         = actionData.value("BeaconToAccesspointTime").toUInt();
    transmissions   = actionData.value("Transmissions").toUInt();
    b2bChan         = actionData.value("BeaconToBeaconChannel").toUInt();
    b2aChan         = actionData.value("BeaconToAccesspointChannel").toUInt();

    m_message = new MPipe_Agaidi_StartB2BRssiMeasurement(b2bTime, b2aTime, transmissions, b2bChan, b2aChan, true);
}

QVariantMap BeaconRssiMeasurementAction::toMap() const
{
    QVariantMap map = ClientAction::toMap();

    int b2bTime, b2aTime, transmissions, b2bChan, b2aChan = 0;
    b2bTime = m_message->b2bTime();
    b2aTime = m_message->b2aTime();
    transmissions = m_message->transmissions();
    b2bChan = m_message->b2bChannel();
    b2aChan = m_message->b2aChannel();
    if(b2bTime < 0 || b2aTime < 0 || transmissions < 0 || b2bChan < 0 || b2aChan < 0)
    {
        /// Message corrupted, return empty map
        map.clear();
        return map;
    }
    map.insert("BeaconToBeaconTime", b2bTime);
    map.insert("BeaconToAccesspointTime", b2aTime);
    map.insert("Transmissions", transmissions);
    map.insert("BeaconToBeaconChannel", b2bChan);
    map.insert("BeaconToAccesspointChannel", b2aChan);
    return map;
}

BeaconRssiMeasurementAction::BeaconRssiMeasurementAction(const QString &id, quint16 b2bTime, quint16 b2aTime, quint8 transmissions, quint8 b2bChannel, quint8 b2aChannel, const QString &apID)
    : ClientAction(id, Action::StartRssiMeasurementActionType, apID)
{
    m_phase = 1;
    m_message = new MPipe_Agaidi_StartB2BRssiMeasurement(b2bTime, b2aTime, transmissions, b2bChannel, b2aChannel, true);
}

BeaconRssiMeasurementAction::~BeaconRssiMeasurementAction()
{
    delete m_message;
}

int BeaconRssiMeasurementAction::duration() const
{
    /// Check if the values are set in the messge object
    int b2bTime = m_message->b2bTime();
    int b2aTime = m_message->b2aTime();
    if(b2bTime < 0 || b2aTime < 0)
    {
        return -1;
    }
    else
    {
        return b2bTime + b2aTime;
    }
}

void BeaconRssiMeasurementAction::run()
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
#ifdef USE_UI
                emit rawOutput("StartRssiMeasurementAction error: Action is in an unknown phase!");
#else
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zz") << ":" << "ERROR. StartRssiMeasurementAction is in an unknown phase!";
#endif
                actionFailed("StartRssiMeasurementAction is in an unknown phase!", true);
            break;
        }
    }
}

void BeaconRssiMeasurementAction::errorHandler(Client::ErrorCode errorCode)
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

void BeaconRssiMeasurementAction::actionTimeout()
{
    m_client->releaseMPipe(this);
    Action::actionTimeout();
}

void BeaconRssiMeasurementAction::messageHandler(const MPipeMessage &receivedMsg)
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
        }
    }
}
