#include "firmwareactions.h"


APFirmwareAction::APFirmwareAction(const QMap<QString, QVariant> &actionData) : ClientAction(actionData)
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

QVariantMap APFirmwareAction::toMap() const
{
    QVariantMap map = ClientAction::toMap();
    map.insert("FirmwareType", m_firmwareType);
    map.insert("FirmwareVersion", m_firmwareVersion);
    map.insert("FirmwareData", m_firmwareData.toBase64());
    return map;
}

void APFirmwareAction::run()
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
//                        emit actionFailed(m_actionID, m_local, "CC430 firmware update error, version number mismatch!", m_actionDetails);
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
//                    /// Go to previous state so we can try again
                        //if(actionFailed("AccessPoint firmware update error, version number mismatch!"))                    
                        //{
                            //m_phase++;
                            //m_state = Paused;
                            //emit actionPaused();
                        //}
                }
//                else
//                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Controller update successful!";
                    /// Update successful
                    phaseDone();
                    run();
//                }
            }
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zz") << ":" << "ERROR. Action in an unknown phase!";
        actionFailed("Action in an unknown phase!", true);
        break;
    }
}


void APFirmwareAction::updateGW()
{

}

void APFirmwareAction::updateAP()
{

}
