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
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Could not write the UID to the gateway after firmware update!";
                        emit logEvent(ErrorEvent, "Error in Action " + actionId, "Failed to rewrite gateway UID after firmware update");
                    }

                    /// @todo write the VID also (or should the gw do it automatically when the UID is written?)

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
                            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! CC430 firmware update failed, version number mismatch!";
//                            emit actionFailed(m_actionID, m_local, "CC430 firmware update error, version number mismatch!", m_actionDetails);
                            /// @test Don't do anything while testing, in the final version we should inform the backend and retry the update (a few times)
        //                    /// Go to previous state so we can try again
                            //if(actionFailed("CC430 firmware update failed, version number mismatch!"))
                            //{
                                //m_phase++;
                                //m_state = Paused;
                                //emit actionPaused();
                            //}
                        }
        //                else
        //                {
                            /// Update successful
                            phaseDone();
                            run();
        //                }
                    }
                    else
                    {
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Could not check the CC430 firmware version, update possibly failed!";
                        m_done = true;
                        //if(actionFailed("Could not check the CC430 firmware version after update. Update possibly failed"))
                        //{
                            //m_phase++;
                            //m_state = Paused;
                            //emit actionPaused();
                        //}
                    }
                }
                else if(m_firmwareType == "AccessPoint")
                {
                    if(m_firmwareVersion != VERSION)
                    {
                        /// Version mismatch
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Controller update failed, version number mismatch!";
                        emit actionFailed(m_actionID, m_local, "AccessPoint firmware update error, version number mismatch!", m_actionDetails);
                        /// @test Don't do anything while testing, in the final version we should inform the backend and retry the update (a few times)
//                        /// Go to previous state so we can try again
                            //if(actionFailed("AccessPoint firmware update error, version number mismatch!"))
                            //{
                                //m_phase++;
                                //m_state = Paused;
                                //emit actionPaused();
                            //}
                    }
//                    else
//                    {
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Controller update successful!";
                        /// Update successful
                        phaseDone();
                        run();
//                    }
                }
            break;

            default:
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zz") << ":" << "ERROR. Action in an unknown phase!";
            actionFailed("Action in an unknown phase!", true);
            break;
        }
    }
}


void ApFirmwareAction::updateGW()
{
    m_state = Running;
    /// Close MPipe connection for the duration of the update
    m_client->closeSerialport();
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe closed for CC430 firmware update";

    /// Delete possible older backup
    if(QFile::exists("CC430FW_old"))
    {
        if(!QFile::remove("CC430FW_old"))
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to delete old CC430 backup firmware file!";
            /// Reconnect MPipe connection
            m_client->openSerialport();
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe connection opened";
            if(actionFailed("APFirmwareAction, failed to delete old CC430 backup firmware file"))
            {
                m_state = Paused;
                emit actionPaused();
            }
            return;
        }
    }

    /// Rename old backup
    if(QFile::exists("CC430FW"))
    {
        if(!QFile::rename("CC430FW","CC430FW_old"))
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename CC430 backup firmware file!";
            /// Reconnect MPipe connection
            m_client->openSerialport();
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe connection opened";
            if(actionFailed("APFirmwareAction. Failed to rename CC430 backup firmware file"))
            {
                m_state = Paused;
                emit actionPaused();
            }
            return;
        }
    }

    /// Write the data to file
    QFile file("CC430FW");
    if(!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to open CC430FW file for writing new CC430 firmware!";
        /// Reconnect MPipe connection
        m_client->openSerialport();
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe connection opened";
        if(actionFailed("APFirmwareAction. Failed to open CC430FW file for writing new CC430 firmware"))
        {
            m_state = Paused;
            emit actionPaused();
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
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to write new CC430 firmware to file!";
        /// Reconnect MPipe connection
        m_client->openSerialport();
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe connection opened";
        if(actionFailed("APFirmwareAction. Failed to write new CC430 firmware to file"))
        {
            m_state = Paused;
            emit actionPaused();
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
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware update successful";
        /// Update successful, remove old backup file
        if(!QFile::remove("CC430FW_old"))
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to delete old backup file!";
//            return;
        }
        /// Reconnect MPipe connection
        m_client->openSerialport();
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe connection opened";
        /// Go to next phase
        m_state = Paused;
        phaseDone();
        run();
    }
    else
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware update failed, reverting to backup.";
        /// Update failed, try to program the old backup to the CC430
        /// Delete the new file
        if(!QFile::remove("CC430FW"))
        {
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename CC430 backup firmware file!";
//                emit actionFailed(m_actionID, m_local, "Failed to rename CC430 backup firmware file", m_actionDetails);
//                return;
        }

        /// Rename backup file
        if(!QFile::rename("CC430FW_old","CC430FW"))
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename CC430 backup firmware file!";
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
                m_state = Paused;
                emit actionPaused();
            }
        }
        else
        {
            /// Oh noes! No running program in the CC430!
            /// inform backend
            if(actionFailed("FATAL ERROR! Failed to update CC430 firmware! Also failed to revert to backup!"))
            {
                m_state = Paused;
                emit actionPaused();
            }
            /// @todo Should we have another way to inform the backend about this?
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "FATAL ERROR! Could not program backup file to CC430";
//            QString error(QTime::currentTime().toString("HH:mm:ss.zzz") + ":" + "FATAL ERROR! Could not program backup file to CC430");
//            qFatal(error.toAscii().data);
        }
        /// Reconnect MPipe connection
        m_client->openSerialport();
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "MPipe connection opened";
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
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware update started";
        /// @todo make the updating asynchronous by connecting QProcess finished to a new APFirmwareAction callback and then checking the exitcode there!
        /// @test Print the data size for test purposes
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware size:" << m_firmwareData.length();
        /// Wait until process finishes, or timeout
        if(!programmer->waitForFinished(100000))
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "CC430 firmware timed out, retrying";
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
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, writing new AP firmware to disk";
    QFile file("Controller_new");
    if(!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to open Controller_new file for writing new firmware!";
        if(incrementFailCounter("Failed to open Controller_new file for writing new firmware"))
        {
            /// Retry
            m_state = Paused;
            emit actionPaused();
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
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to write all data to new AP firmware file!";
        if(incrementFailCounter("Failed to write all data to new AP firmware file"))
        {
            /// Retry
            m_state = Paused;
            emit actionPaused();
        }
        return;
    }

    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, wrote new AP firmware to disk. Deleting old backup";
    /// Delete old backup
    if(QFile::exists("Controller_old"))
    {
        if(!QFile::remove("Controller_old"))
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, failed to delete old backup file.";
//            return;
        }
    }

    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, deleted old backup. Backing up current version.";
    /// Rename current program file
    if(!QFile::rename("Controller","Controller_old"))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename current program file!";
//        return;
    }

    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, current version backed up. Renaming new version as \"Controller\".";
    /// Rename new program file
    if(!QFile::rename("Controller_new","Controller"))
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. APFirmwareAction, failed to rename new program file, reverting to backup!";
        QFile::rename("Controller_old","Controller");    /// @todo Check return value!
        if(incrementFailCounter("Failed to rename new program file, reverting to backup"))
        {
            /// Retry
            m_state = Paused;
            emit actionPaused();
        }
        return;
    }

    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "APFirmwareAction, AP FW updated, restarting software.";
    /// Decrement phase and emit apFirmwareUpdated 
    phaseDone();
    emit apFirmwareUpdated();
} 
