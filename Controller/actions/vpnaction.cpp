#include "vpnaction.h"

VpnAction::VpnAction(const QMap<QString, QVariant> &actionData) : ApAction(actionData)
{
    m_maxWait = 20000;  ///< 20 seconds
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
                    /// Check if the connection is already open just in case
                    if(checkForConnection("tap0"))
                    {
                        /// tap0 interface found, vpn already connected, phase done
                        phaseDone();
                        pauseAction();
                        return;
                    }

                    /// @todo Start the timer(?)
                    /// Start options (nonblock):
                    /// 1. QProcess startDetached
                    /// 2. system() call with '&' run in bg


                    /// Start the openvpn daemon
                    if(!QProcess::startDetached("openvpn /etc/openvpn/client.conf"))
                    {
                        /// @note this branch might be unnecessary. startDetached should always return true as long as the AP has the openvpn daemon installed
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. VpnAction, failed to start openvpn";
                        if(actionFailed("VpnAction, failed to start openvpn"))
                        {
                            /// Pause the Action
                            pauseAction();
                        }
                    }
                    else
                    {
                        /// Wait until the tap0 interface is established
                        QTime wait;
                        wait.start();   ///< This is done to measure how long have we waited
                        do
                        {
                            /// Go to event loop, while we wait for the interface to open
                            /// @note This is a bit ugly way to do this. Proper way would be to run in a separate thread or make a new phase that we use to check for the "tap0" interface
                            QCoreApplication::processEvents(QEventLoop::AllEvents, 1000);
                            if(checkForConnection("tap0"))
                            {
                                /// tap0 interface found, vpn connected, phase done
                                phaseDone();
                                pauseAction();
                                return;
                            }
                        }
                        while(wait.elapsed() < m_maxWait);    ///< Connecting on 3G should take about 10 seconds (needs more testing!)

                        /// Timeout
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. VpnAction, failed to connect openvpn";
                        if(actionFailed("VpnAction, failed to connect openvpn"))
                        {
                            /// Pause the Action
                            pauseAction();
                        }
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
                        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. VpnAction, failed to kill openvpn";
                        if(actionFailed("VpnAction, failed to kill openvpn"))
                        {
                            /// Pause the Action
                            pauseAction();
                        }
                    }
                    else
                    {
                        /// Check process exit & status codes here?
                        /// Check if tap0 interface is gone?
                        emit vpnDisconnected();
                        phaseDone();
                        pauseAction();
                    }
                }
            }
            break;

            case 0:
                m_state = Done;
                emit actionStopped(this);
            break;

            case -1:
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zz") << ":" << "ERROR. VpnAction missing the \"Operation\" parameter";
                actionFailed("VpnAction missing the \"Operation\" parameter", true);
            break;

            default:
                qDebug() << QTime::currentTime().toString("HH:mm:ss.zz") << ":" << "ERROR. VpnAction in an unknown phase!";
                actionFailed("VpnAction in an unknown phase!", true);
            break;
        }
    }
}

bool VpnAction::checkForConnection(const QString &interfaceName) const
{
    QList<QNetworkInterface> interfaces = QNetworkInterface::allInterfaces();
    foreach(QNetworkInterface interface, interfaces)
    {
        if(interface.name() == interfaceName)
        {
            /// Check the flags
            if(interface.flags().testFlag(QNetworkInterface::IsUp) && interface.flags().testFlag(QNetworkInterface::IsRunning))
            {
                /// Get the IPv4 address of the interface
                QList<QNetworkAddressEntry> entries = interface.addressEntries();
                foreach(QNetworkAddressEntry entry, entries)
                {
                    if(entry.ip().protocol() == QAbstractSocket::IPv4Protocol)
                    {
                        emit vpnConnected(entry.ip().toString());
                        return true;
                    }
                }
            }
        }
    }
    return false;
}
