/// ======================================================================
///
/// Copyright (C) 2013, Agaidi Oy
/// All Rights Reserved
///
/// =======================================================================
///
/// @file       isfbaction.cpp
/// @author     Matti Nordström / AGAIDI Oy
/// @version    V1.1
/// @date       22 May 2013
/// @brief      Action(s) used to read & write local & remote ISFB files
/// @ingroup    Action
///
/// =======================================================================

#include "isfbaction.h"

IsfbAction::IsfbAction(const QMap<QString, QVariant> &actionData) : ClientAction(actionData)
{
    m_isfbActionType = (IsfbActionType)actionData.value("ReadWrite").toInt();
    m_data           = QByteArray::fromBase64(actionData.value("Payload").toString().toAscii());
    m_fileId         = actionData.value("FileId").toUInt();

    if(m_apId == m_targetId)
    {
        m_remoteIsfbAction = false;
    }
    else
    {
        m_remoteIsfbAction = true;
    }

    if(!actionData.contains("ActionPhase"))
    {
        m_phase = 1;
    }
}

/// For local write Actions
IsfbAction::IsfbAction(const QString &actionId, const QString &apId, const quint8 fileId, const QByteArray &data)
    : ClientAction(actionId, Action::IsfbActionType, m_apId)
{
    m_apId             = apId;
    m_targetId         = apId;
    m_isfbActionType   = WriteAction;
    m_remoteIsfbAction = false;
    m_data             = data;
    m_fileId           = fileId;
    m_phase            = 1;
}

/// For local read Actions
IsfbAction::IsfbAction(const QString &actionId, const QString &apId, const quint8 fileId)
    : ClientAction(actionId, Action::IsfbActionType, m_apId)
{
    m_apId             = apId;
    m_targetId         = apId;
    m_isfbActionType   = ReadAction;
    m_remoteIsfbAction = false;
    m_fileId           = fileId;
    m_phase            = 1;
}

/// For remote write Actions
IsfbAction::IsfbAction(const QString &actionId, const QString &apId, const QString &targetId, const quint8 fileId, const QByteArray &data)
    : ClientAction(actionId, Action::IsfbActionType, m_apId)
{
    m_apId             = apId;
    m_isfbActionType   = WriteAction;
    m_remoteIsfbAction = true;
    m_data             = data;
    m_targetId         = targetId;
    m_fileId           = fileId;
    m_phase            = 1;
}

/// For remote read Actions
IsfbAction::IsfbAction(const QString &actionId, const QString &apId, const QString &targetId, const quint8 fileId)
    : ClientAction(actionId, Action::IsfbActionType, m_apId)
{
    m_apId             = apId;
    m_isfbActionType   = ReadAction;
    m_remoteIsfbAction = true;
    m_targetId         = targetId;
    m_fileId           = fileId;
    m_phase            = 1;
}

QVariantMap IsfbAction::toMap() const
{
    QVariantMap map = ClientAction::toMap();
    map.insert("ReadWrite", (int)m_isfbActionType);
    map.insert("FileId", m_fileId);
    map.insert("Payload", m_data.toBase64());
    return map;
}

void IsfbAction::error(Client::ErrorCode errorCode)
{
    if(actionFailed("Error " + QString::number(errorCode) + " while running ISFBAction"))
    {
        /// Try again
        pauseAction();
    }
}

void IsfbAction::readResult(QString tagId, quint8 rssi, quint8 fileId, quint8 offset, QByteArray data)
{
    Q_UNUSED(offset);   ///< We always read the whole file. (Should we then check if offset == 0?)
    Q_UNUSED(rssi);

    /// Check tagId
    if(tagId == m_targetId && fileId == m_fileId)
    {
        /// @todo Can we somehow check if the read was successful?
        m_actionTimer->stop();

        /// Forward data
        emit readResult(fileId, data);

        //m_waitingForResponse = false;
        //m_running = false;

        phaseDone();
        pauseAction();
    }
    else
    {
        /// Wrong tag or file
    }
}

void IsfbAction::writeResult(QString tagId, quint8 rssi, quint8 fileId, ALP::FileError errorValue)
{
    /// @todo Do something with the RSSI value
    Q_UNUSED(rssi);
    if(tagId == m_targetId && fileId == m_fileId)
    {
        m_actionTimer->stop();
        //m_waitingForResponse = false;
        //resetRadioFailCounter();

        if((ALP::FileError)errorValue == ALP::FileError_NoError)
        {
            /// Write OK, change state
            phaseDone();
        }
        else
        {
            if(!actionFailed("Failed to write data to tag" + tagId + " file 0x" + QString::number(fileId, 16)))
            {
                return;
            }
        }
        pauseAction();
    }
    else
    {
        /// Wrong tag or file!
    }
}

void IsfbAction::run()
{
    if(m_state == Undone || m_state == Paused)
    {
        switch(m_phase)
        {
            case 1:
            /// @todo Should non-remote ISFB actions be made as their own separate Actions?
            if(m_remoteIsfbAction)
            {
                m_comm->setFrameControlFlags(0x00);
                m_comm->setFrameControlFlagMask(0x00);
//                m_comm->setClientResponseTimeout(100);
                /// @todo check m_broadcast!
                /// Check if we need to send a synctrain
                if(m_useSyncTrain)
                {
                    m_comm->setClientResponseTimeout(m_syncTrainLength + 1000);
                    if(m_isfbActionType == WriteAction)
                    {
                        m_comm->write(this, m_targetId.toULongLong(NULL, 16), m_fileId, ALP::ISFB, 0, m_data, true);
                    }
                    else if(m_isfbActionType == ReadAction)
                    {
                        m_comm->read(this, m_targetId.toULongLong(NULL, 16), m_fileId, ALP::ISFB, 0, 0xFF, 0x01, ALP::ISFB, 0, true);
                    }
                }
                else
                {
                    m_comm->setClientResponseTimeout(100);
                    if(m_isfbActionType == WriteAction)
                    {
                        m_comm->write(this, m_targetId.toULongLong(NULL, 16), m_fileId, ALP::ISFB, 0, m_data, false);
                    }
                    else if(m_isfbActionType == ReadAction)
                    {
                        m_comm->read(this, m_targetId.toULongLong(NULL, 16), m_fileId, ALP::ISFB, 0, 0xFF, 0x01, ALP::ISFB, 0, false);
                    }
                }

                m_state = Running;
                m_actionTimer->start();
            }
            else
            {
                m_actionTimer->start();
                m_state = Running;

                bool retval = false;
                if(m_isfbActionType == WriteAction)
                {
                    retval = m_server->writeToISF(m_fileId, 0, m_data);

                    if(retval)
                    {
#ifdef USE_UI
                        emit rawOutput("ISFBAction: Successfully wrote data to file " + QString::number(m_fileId, 16).toUpper());
#else
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ISFBAction, successfully wrote data to file" << QString::number(m_fileId, 16).toUpper();
#endif
                    }
                }
                else if(m_isfbActionType == ReadAction)
                {
                    retval = m_server->readFromISF(m_fileId, 0, 0, m_data);

                    if(retval)
                    {
                        /// send read data to backend
                        emit readResult(m_fileId, m_data);

#ifdef USE_UI
                        emit rawOutput("ISFBAction: Successfully read data from file " + QString::number(m_fileId, 16).toUpper());
#else
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ISFBAction, successfully read data from file" << QString::number(m_fileId, 16).toUpper();
#endif
                    }
                }

                m_actionTimer->stop();
                m_state = Paused;
                /// If the Action was successful, go to next phase
                if(retval)
                {
                    phaseDone();
                    run();  /// Run the final phase
                }
                else
                {
                    if(m_isfbActionType == WriteAction)
                    {
#ifdef USE_UI
                        emit rawOutput("ISFBAction error: Failed to write data to local file" + QString::number(m_fileId, 16));
#else
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. ISFBAction, failed to write data to local file" << QString::number(m_fileId, 16);
#endif
                        if(actionFailed("Failed to write data to local file 0x" + QString::number(m_fileId, 16)))
                        {
                            /// Try again
                            pauseAction();
                        }
                    }
                    else if(m_isfbActionType == ReadAction)
                    {
#ifdef USE_UI
                        emit rawOutput("ISFBAction error: Failed to read data from local file" + QString::number(m_fileId, 16));
#else
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. ISFBAction, failed to read data from local file" << QString::number(m_fileId, 16);
#endif
                        if(actionFailed("Failed to read data from to local file 0x" + QString::number(m_fileId, 16)))
                        {
                            /// Try again
                            pauseAction();
                        }
                    }
                }
            }
            break;

            case 0:
                m_state = Done;
                emit actionStopped(this);
            break;

            default:
#ifdef USE_UI
                emit rawOutput("IsfbAction error: Action is in an unknown phase!");
#else
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zz") << ":" << "ERROR. IsfbAction in an unknown phase!";
#endif
                actionFailed("IsfbAction in an unknown phase!", true);
            break;
        }
    }
}

