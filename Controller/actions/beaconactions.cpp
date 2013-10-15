/// ======================================================================
///
/// Copyright (C) 2013, Agaidi Oy
/// All Rights Reserved
///
/// =======================================================================
///
/// @file       beaconactions.cpp
/// @author     Matti Nordström / AGAIDI Oy
/// @version    V1.1
/// @date       22 May 2013
/// @brief      Beacon related Actions
/// @ingroup    Action
///
/// =======================================================================

#include "beaconactions.h"


ResetBeaconAction::ResetBeaconAction(const QMap<QString, QVariant> &action) : ClientAction(action)
{
    m_phase = 1;
    m_useSyncTrain = false;
}

void ResetBeaconAction::run()
{
    if(m_state == Undone || m_state == Paused)
    {
        switch(m_phase)
        {
            case 1:
            {
                //QObject::connect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)), Qt::UniqueConnection);
                //QObject::connect(m_comm, SIGNAL(shellCommandResult(QString,uchar,uchar,uchar,QByteArray)), this, SLOT(basicCommunicationShellCommandResult(QString,uchar,uchar,uchar,QByteArray)), Qt::UniqueConnection);

                m_comm->setDialogResponseTimeout(200);
                m_comm->setSessionTimeout(220);
                m_comm->setClientResponseTimeout(250);
                m_comm->setFrameControlFlags(32);
                m_comm->setFrameControlFlagMask(32);

                QString vid = m_targetId.left(2) + m_targetId.right(2);
                m_comm->unicastFastShellCommand(this, vid, Client::ResetBeaconPort, Client::ResetBeaconPort, QByteArray(), m_useSyncTrain, true);

                m_actionTimer->start(1000);
                m_state = Running;
            }
            break;

            case 0:
                m_state = Done;
                emit actionStopped(this);
            break;

            default:
#ifdef USE_UI
                emit rawOutput("ResetBeaconAction error: Action is in an unknown phase!");
#else
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zz") << ":" << "ERROR. Action in an unknown phase!";
#endif
                actionFailed("Action in an unknown phase!", true);
            break;
        }
    }
}

void ResetBeaconAction::shellCommandResult(const QString &tagId, uchar rssi, uchar sourcePort, uchar destinationPort, const QByteArray &data)
{
    Q_UNUSED(rssi);
    Q_UNUSED(data);
    /// Check tagID
    if(tagId != (m_targetId.left(2) + m_targetId.right(2)))   /// VID
    {
#ifdef USE_UI
        emit rawOutput("ResetBeaconAction warning: Shell command response received from different tag than expected. ID: " + tagId);
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: Shell command response received from different tag than expected. ID:" << tagId;
#endif
        /// Can we just ignore this?
        return;
    }

    m_actionTimer->stop();
    //QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)));
    //QObject::disconnect(m_comm, SIGNAL(shellCommandResult(QString,uchar,uchar,uchar,QByteArray)), this, SLOT(basicCommunicationShellCommandResult(QString,uchar,uchar,uchar,QByteArray)));

    /// Send rssi data to backend
//    emit uploadRSSI(QString::number(tagID, 16).toUpper(), (qint8)rssi);

    /// Check source-/destination ports
    if(sourcePort == destinationPort)
    {
        phaseDone();
    }
    else
    {
        if(!actionFailed("Failed to reset beacon. Source port:" + QString::number(sourcePort, 16) + " Destination port:" + QString::number(destinationPort, 16)))
        {
            return;
        }
    }
    pauseAction();
}

void ResetBeaconAction::error(Client::ErrorCode errorCode)  /// errorCode == Client::ErrorCode
{
    m_actionTimer->stop();

    //QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)));
    //QObject::disconnect(m_comm, SIGNAL(shellCommandResult(QString,uchar,uchar,uchar,QByteArray)), this, SLOT(basicCommunicationShellCommandResult(QString,uchar,uchar,uchar,QByteArray)));

    /// check errorCode
    if(errorCode == Client::Timeout)
    {
        /// We need to send the synctrain again if there was an error
        /// @obsolete this is now done in the incrementFailCounter method when needed
//        if(m_syncTrain) m_running = false;
//        m_currentPktNum = 0;
    }

#ifdef USE_UI
    emit rawOutput("ResetBeaconAction error: BasicCommunication Error code: " + errorCode);
#else
    qDebug() << "basicCommunicationError Error code:" << errorCode;
#endif
    if(actionFailed("Failed to reset beacon. BasicCommunication Error code:" + QString::number(errorCode, 16)))
    {
        pauseAction();
    }
}
