#include "vpnaction.h"

VpnAction::VpnAction(const QMap<QString, QVariant> &actionData) : ApAction(actionData)
{
    m_phase = 1;
    if(actionData.value("Operation").toString() == "Connect")
    {
        m_connect = true;
    }
    else if(actionData.value("Operation").toString() == "Disconnect")
    {
        m_connect = false;
    }
    else
    {
        /// m_phase is set to -1 here to make the Action go to the default-branch in the run method switch case, which will then call actionFailed
        /// We can't call actionFailed here because no signals are connected so the Action will never get deleted
        m_phase = -1;
//        actionFailed("VpnAction missing the \"Operation\" parameter", true);
    }
}

void VpnAction::run()
{
    if(m_state == Undone || m_state == Paused)
    {
        switch(m_phase)
        {
            case 1:
            {
                if(m_connect)
                {
                    /// Start options (nonblock):
                    /// 1. QProcess startDetached
                    /// 2. system() call with '&' run in bg

                    /// Start the openvpn daemon
                    if(!QProcess::startDetached("openvpn /etc/openvpn/client.conf"))
                    {
                        /// @note this if-branch might be unnecessary. startDetached should always return true as long as the AP has the openvpn daemon installed
#ifdef USE_UI
                        emit rawOutput("VpnAction error: Failed to start openvpn");
#else
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. VpnAction, failed to start openvpn";
#endif
                        if(actionFailed("VpnAction, failed to start openvpn"))
                        {
                            /// Pause the Action
                            pauseAction();
                        }
                    }
                    else
                    {
                        m_state = Running;
                        m_actionTimer->start();    /// @note This timeout should be set to something different than the default (i.e. bigger that the vpn status check interval)
                    }
                }
                else
                {
                    /// Kill the openvpn daemon
                    QProcess kill;
                    kill.start("killall openvpn");

                    if(!kill.waitForFinished(10000))
                    {
                        /// Can this ever happen? killall should _always_ return immediately?
#ifdef USE_UI
                        emit rawOutput("VpnAction error: Failed to kill openvpn");
#else
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. VpnAction, failed to kill openvpn";
#endif
                        if(actionFailed("VpnAction, failed to kill openvpn"))
                        {
                            /// Pause the Action
                            pauseAction();
                        }
                    }
                    else
                    {
                        m_state = Running;
                        m_actionTimer->start();    /// @note This timeout should be set to something different than the default (i.e. bigger that the vpn status check interval)
//                        /// Check process exit & status codes here?
//                        /// Check if tap0 interface is gone?
//                        emit vpnDisconnected();
//                        phaseDone();
//                        pauseAction();
                    }
                }
            }
            break;

            case 0:
                m_state = Done;
                emit actionStopped(this);
            break;

            case -1:
#ifdef USE_UI
                emit rawOutput("VpnAction error: Action is missing the \"Operation\" parameter");
#else
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zz") << ":" << "ERROR. VpnAction missing the \"Operation\" parameter";
#endif
                actionFailed("VpnAction missing the \"Operation\" parameter", true);
            break;

            default:
#ifdef USE_UI
                emit rawOutput("VpnAction error: Action is in an unknown phase!");
#else
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zz") << ":" << "ERROR. VpnAction in an unknown phase!";
#endif
                actionFailed("VpnAction in an unknown phase!", true);
            break;
        }
    }
}

//void VpnAction::vpnConnected()
//{
    ///// Check if this is a connect-Action
    //if(m_connect)
    //{
        ///// Check if the Action is in the correct phase and is running
        //if(m_phase == 1 && m_state == Running)
        //{
            ///// Phase done
            //m_actionTimer->stop();
            //phaseDone();
            //pauseAction();
        //}
    //}
//}

//void VpnAction::vpnDisconnected()
//{
    ///// Check if this is a connect-Action
    //if(!m_connect)
    //{
        ///// Check if the Action is in the correct phase
        //if(m_phase == 1 && m_state == Running)
        //{
            ///// Phase done
            //m_actionTimer->stop();
            //phaseDone();
            //pauseAction();
        //}
    //}
//}

void VpnAction::vpnStateChanged(const QString &vpnAddress, bool vpnConnected, const QString &vpnIp)
{
    /// We don't care about the server address or IP here
    Q_UNUSED(vpnAddress);
    Q_UNUSED(vpnIp);
    if(vpnConnected == m_connect)    ///< Check if the Action type & the current vpn state match
    {
        /// Check if the Action is in the correct phase
        if(m_phase == 1 && m_state == Running)
        {
            /// Phase done
            m_actionTimer->stop();
            phaseDone();
            pauseAction();
        }
    }
}


QVariantMap VpnAction::toMap() const
{
    QVariantMap map = ApAction::toMap();
    if(m_connect)
    {
        map.insert("Operation", "Connect");
    }
    else
    {
        map.insert("Operation", "Disconnect");
    }
    return map;
}
