/// ======================================================================
///
/// Copyright (C) 2013, Agaidi Oy
/// All Rights Reserved
///
/// =======================================================================
///
/// @file       firmwareactions.cpp
/// @author     Matti Nordström / AGAIDI Oy
/// @version    V1.1
/// @date       22 May 2013
/// @brief      Actions related updating the firmwares of various devices
/// @ingroup    Action
///
/// =======================================================================

#include "firmwareactions.h"


ApFirmwareAction::ApFirmwareAction(const QMap<QString, QVariant> &actionData) : ClientAction(actionData)
{
    m_firmwareType = actionData.value("FirmwareType").toString();
    m_firmwareVersion = actionData.value("FirmwareVersion").toString();

    m_firmwareData = QByteArray::fromBase64(actionData.value("FirmwareData").toByteArray());

    /// If the map doesn't have a "Phase" value, set the m_phase to default
    /// If it has a "Phase" value, then it was already set in the base class constructor and we can ignore it here
    /// This happens when the actionData is from an Action that was loaded from disk instead
    if(!actionData.contains("ActionPhase"))
    {
        m_phase = 2;
    }
}

QVariantMap ApFirmwareAction::toMap() const
{
    QVariantMap map = ClientAction::toMap();
    map.insert("FirmwareType", m_firmwareType);
    map.insert("FirmwareVersion", m_firmwareVersion);
    map.insert("FirmwareData", m_firmwareData.toBase64());
    return map;
}

void ApFirmwareAction::run()
{
    if(m_state == Undone || m_state == Paused)
    {
        switch(m_phase)
        {
            case 2:
                if(m_firmwareType == "Cc430")
                {
                    updateGW();
                }
                else if(m_firmwareType == "AccessPoint")
                {
                    updateAP();
                }
                else
                {
                    actionFailed("Error. Incorrect or unknown FirmwareAction type " + m_firmwareType, true);
                }
            break;

            case 1:
                /// @todo Check if the update was successful and redo it if necessary
                if(m_firmwareType == "Cc430")
                {
                    /// Write APID
                    int i = 0;
                    while(i < 10 && !m_server->setUID(m_apId.toULongLong(0, 16)))
                    {
                        Client::SleeperThread::msleep(10);
                        i++;
                    }

                    if(i >= 10)
                    {
                        /// Wrong UID!
#ifdef USE_UI
                        emit rawOutput("ApFirmwareActio Error! Could not write the UID to the gateway after firmware update!");
#else
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Could not write the UID to the gateway after firmware update!";
#endif
                        emit logEvent(Client::ErrorEvent, "Error in APFirmwareAction " + m_actionId, "Failed to rewrite gateway UID after firmware update");
                    }

                    /// Write VID
                    i = 0;
                    quint16 vid = (m_apId.left(2) + m_apId.right(2)).toUShort(0, 16);
                    while(i < 10 && !m_server->setVID(vid))
                    {
                        Client::SleeperThread::msleep(10);
                        i++;
                    }
                    if(i >= 10)
                    {
                        /// Wrong VID!
#ifdef USE_UI
                        emit rawOutput("ApFirmwareActio Error! Could not write the VID to the gateway after firmware update!");
#else
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Could not write the VID to the gateway after firmware update!";
#endif
                    }

                    /// Read the firware version from ISFB file 0x01
                    bool ok = false;
                    QString version;
                    i = 0;
                    while(!ok && i < 10)
                    {
                        version = m_server->firmwareAndVersion(ok);
                        i++;
                    }

                    if(ok)
                    {
                        if(version != m_firmwareVersion)
                        {
                            /// Version mismatch
#ifdef USE_UI
                            emit rawOutput("ApFirmwareAction: CC430 firmware update error, version number mismatch!");
#else
                            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! CC430 firmware update failed, version number mismatch!";
#endif
                            actionFailed("CC430 firmware update error, version number mismatch!", true);
                        }
                        else
                        {
                            /// Update successful
                            phaseDone();
                            pauseAction();
                        }
                    }
                    else
                    {
#ifdef USE_UI
                        emit rawOutput("ApFirmwareAction Error: Could not check the CC430 firmware version, update possibly failed!");
#else
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Could not check the CC430 firmware version, update possibly failed!";
#endif
                        actionFailed("CC430 firmware update error. Could not check the CC430 firmware version after update. Update possibly failed", true);
                    }
                }
                else if(m_firmwareType == "AccessPoint")
                {
                    if(m_firmwareVersion != VERSION)
                    {
                        /// Version mismatch. Action failed.
#ifdef USE_UI
                        emit rawOutput("ApFirmwareAction Error! Controller update failed, version number mismatch!");
#else
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Controller update failed, version number mismatch!";
#endif
                        actionFailed("AccessPoint firmware update error, version number mismatch!", true);
                    }
                    else
                    {
#ifdef USE_UI
                        emit rawOutput("ApFirmwareAction Error: Controller update successful!");
#else
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Controller update successful!";
#endif
                        /// Update successful
                        phaseDone();
                        pauseAction();
                    }
                }
            break;

            case 0:
                m_state = Done;
                emit actionStopped(this);
            break;

            default:
#ifdef USE_UI
            emit rawOutput("ApFirmwareAction Error: Action in an unknown phase!");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zz") << ":" << "ERROR. FirmwareAction in an unknown phase!";
#endif
            actionFailed("FirmwareAction in an unknown phase!", true);
            break;
        }
    }
}


void ApFirmwareAction::updateGW()
{
    m_state = Running;
    /// Close MPipe connection for the duration of the update
    m_client->closeSerialport();
#ifdef USE_UI
    emit rawOutput("ApFirmwareAction: MPipe closed for CC430 firmware update");
#else
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe closed for CC430 firmware update";
#endif

    /// Delete possible older backup
    if(QFile::exists("CC430FW_old"))
    {
        if(!QFile::remove("CC430FW_old"))
        {
#ifdef USE_UI
            emit rawOutput("ApFirmwareAction Error: Failed to delete old CC430 backup firmware file!");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to delete old CC430 backup firmware file!";
#endif
            /// Reconnect MPipe connection
            m_client->openSerialport();
            if(actionFailed("APFirmwareAction, failed to delete old CC430 backup firmware file"))
            {
                pauseAction();
            }
            return;
        }
    }

    /// Rename old backup
    if(QFile::exists("CC430FW"))
    {
        if(!QFile::rename("CC430FW","CC430FW_old"))
        {
#ifdef USE_UI
            emit rawOutput("APFirmwareAction error: Failed to rename CC430 backup firmware file!");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename CC430 backup firmware file!";
#endif
            /// Reconnect MPipe connection
            m_client->openSerialport();
            if(actionFailed("APFirmwareAction. Failed to rename CC430 backup firmware file"))
            {
                pauseAction();
            }
            return;
        }
    }

    /// Write the data to file
    QFile file("CC430FW");
    if(!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
#ifdef USE_UI
        emit rawOutput("ApFirmwareAction error: Failed to open CC430FW file for writing new CC430 firmware!");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to open CC430FW file for writing new CC430 firmware!";
#endif
        /// Reconnect MPipe connection
        m_client->openSerialport();
        if(actionFailed("APFirmwareAction. Failed to open CC430FW file for writing new CC430 firmware"))
        {
            pauseAction();
        }
        return;
    }

    /// Write data to file
    int bytesWritten = 0;
    int tries = 0;
    do
    {
        bytesWritten += file.write(m_firmwareData.data() + bytesWritten, m_firmwareData.length() - bytesWritten);
    } while(bytesWritten < m_firmwareData.length() && ++tries < 20);

    file.flush();
    file.close();

    /// Check if all data was written or if the write "timed out"
    if(bytesWritten < m_firmwareData.length())
    {
#ifdef USE_UI
        emit rawOutput("ApFirmwareAction error: Failed to write new CC430 firmware to file!");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to write new CC430 firmware to file!";
#endif
        /// Reconnect MPipe connection
        m_client->openSerialport();
        if(actionFailed("APFirmwareAction. Failed to write new CC430 firmware to file"))
        {
            pauseAction();
        }
        return;
    }

    /// Update firmware
    QString arguments = "-f CC430FW -s ";
    arguments.append(m_client->serialportName());
#ifdef Q_WS_QWS
    arguments.append(" -e");
#else
    arguments.append(" -d");
#endif

    /// Try to update
    if(runCC430Programmer(arguments))
    {
#ifdef USE_UI
        emit rawOutput("ApFirmwareAction: CC430 firmware update successful");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware update successful";
#endif
        /// Update successful, remove old backup file
        if(!QFile::remove("CC430FW_old"))
        {
#ifdef USE_UI
            emit rawOutput("APFirmwareAction error: Failed to delete old backup file!");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to delete old backup file!";
#endif
//            return;
        }
        /// Reconnect MPipe connection
        m_client->openSerialport();
        /// Go to next phase
        phaseDone();
        pauseAction();
    }
    else
    {
#ifdef USE_UI
        emit rawOutput("ApFirmwareAction error: CC430 firmware update failed, reverting to backup.");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware update failed, reverting to backup.";
#endif
        /// Update failed, try to program the old backup to the CC430
        /// Delete the new file
        if(!QFile::remove("CC430FW"))
        {
#ifdef USE_UI
                emit rawOutput("ApFirmwareAction: Failed to rename CC430 backup firmware file!");
#else
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename CC430 backup firmware file!";
#endif
//                emit actionFailed(m_actionID, m_local, "Failed to rename CC430 backup firmware file", m_actionDetails);
//                return;
        }

        /// Rename backup file
        if(!QFile::rename("CC430FW_old","CC430FW"))
        {
#ifdef USE_UI
            emit rawOutput("ApFirmwareAction: Failed to rename CC430 backup firmware file!");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename CC430 backup firmware file!";
#endif
//            emit actionFailed(m_actionID, m_local, "Failed to rename CC430 backup firmware file", m_actionDetails);
//            return;
        }
        //arguments.clear();
        //arguments = "-f CC430FW_old -s ";
        //arguments.append(m_client->serialportName());
//#ifdef Q_WS_QWS
        //arguments.append(" -e");
//#else
        //arguments.append(" -d");
//#endif

        /// Check if the update was successful
        if(runCC430Programmer(arguments))
        {
            /// inform backend
            if(actionFailed("Failed to update CC430 firmware, reverted to backup"))
            {
                pauseAction();
            }
        }
        else
        {
            /// Oh noes! No running program in the CC430!
            /// inform backend
            if(actionFailed("FATAL ERROR! Failed to update CC430 firmware! Also failed to revert to backup!"))
            {
                pauseAction();
            }
            /// @todo Should we have another way to inform the backend about this?
#ifdef USE_UI
            emit rawOutput("ApFirmwareAction fatal error: Could not program backup file to CC430");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "FATAL ERROR! Could not program backup file to CC430";
#endif
//            QString error(QTime::currentTime().toString("HH:mm:ss.zzz") + ":" + "FATAL ERROR! Could not program backup file to CC430");
//            qFatal(error.toAscii().data);
        }
        /// Reconnect MPipe connection
        m_client->openSerialport();
        /// Wait for a while so the uC boots up
        /// @todo Wait for the "START" logger message that the uC sends after it has booted up
        Client::SleeperThread::msleep(2000);
    }
}

bool ApFirmwareAction::runCC430Programmer(QString &args)
{
    /// Fix possible whitespace derps
    args = args.simplified();
    /// Add the program call to args
    args.prepend("./CC430Programmer ");
    /// Create process object
    QProcess *programmer = new QProcess();
    int retval = 0, i = 0;
    QProcess::ExitStatus status = QProcess::NormalExit;
    do
    {
        /// Start process
        programmer->start(args);
#ifdef USE_UI
        emit rawOutput("ApFirmwareAction: CC430 firmware update started");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware update started";
#endif
        /// @todo make the updating asynchronous by connecting QProcess finished to a new APFirmwareAction callback and then checking the exitcode there!
        /// Wait until process finishes, or timeout
        if(!programmer->waitForFinished(100000))
        {
#ifdef USE_UI
            emit rawOutput("ApFirmwareAction: CC430 firmware timed out, retrying");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware timed out, retrying";
#endif
            /// Programmer hanged, call terminate
            programmer->terminate();
            if(!programmer->waitForFinished(5000))
            {
                /// Still no response, call kill
                programmer->kill();
            }
        }
        /// Check program output for success
        retval = programmer->exitCode();
        status = programmer->exitStatus();
    } while(((retval != 0) || (status != QProcess::NormalExit)) && (++i < 5));

    delete programmer;
    return retval == 0 && status == QProcess::NormalExit;
}

void ApFirmwareAction::updateAP()
{
    /// Write the data to file
#ifdef USE_UI
    emit rawOutput("APFirmwareAction: writing new AP firmware to disk");
#else
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, writing new AP firmware to disk";
#endif
    QFile file("Controller_new");
    if(!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
#ifdef USE_UI
        emit rawOutput("ApFirmwareAction error: failed to open Controller_new file for writing new firmware!");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to open Controller_new file for writing new firmware!";
#endif
        if(actionFailed("Failed to open Controller_new file for writing new firmware"))
        {
            /// Retry
            pauseAction();
        }
        return;
    }

    /// Write data to file
    int bytesWritten = 0;
    int tries = 0;
    do
    {
        bytesWritten += file.write(m_firmwareData.data() + bytesWritten, m_firmwareData.length() - bytesWritten);
    } while(bytesWritten < m_firmwareData.length() && ++tries < 20);

    file.flush();
    file.close();

    /// Check if all data was written or if the write "timed out"
    if(bytesWritten < m_firmwareData.length())
    {
#ifdef USE_UI
        emit rawOutput("ApFirmwareAction error: Failed to write all data to new AP firmware file!");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to write all data to new AP firmware file!";
#endif
        if(actionFailed("Failed to write all data to new AP firmware file"))
        {
            /// Retry
            pauseAction();
        }
        return;
    }

//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, wrote new AP firmware to disk. Deleting old backup";
    /// Delete old backup
    if(QFile::exists("Controller_old"))
    {
        if(!QFile::remove("Controller_old"))
        {
#ifdef USE_UI
            emit rawOutput("APFirmwareAction: Failed to delete old backup file.");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, failed to delete old backup file.";
#endif
//            return;
        }
    }

//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, deleted old backup. Backing up current version.";
    /// Rename current program file
    if(!QFile::rename("Controller","Controller_old"))
    {
#ifdef USE_UI
        emit rawOutput("ApFirmwareAction: Failed to rename current program file!");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename current program file!";
#endif
//        return;
    }

//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, current version backed up. Renaming new version as \"Controller\".";
    /// Rename new program file
    if(!QFile::rename("Controller_new","Controller"))
    {
#ifdef USE_UI
        emit rawOutput("ApFirmwareAction error: Failed to rename new program file, reverting to backup!");
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename new program file, reverting to backup!";
#endif
        QFile::rename("Controller_old","Controller");    /// @todo Check return value!
        if(actionFailed("Failed to rename new program file, reverting to backup"))
        {
            /// Retry
            pauseAction();
        }
        return;
    }

#ifdef USE_UI
    emit rawOutput("APFirmwareAction: AP FW updated, restarting software.");
#else
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, AP FW updated, restarting software.";
#endif
    /// Decrement phase and emit apFirmwareUpdated
    phaseDone();
    m_state = Paused;
    emit apFirmwareUpdated();
} 
