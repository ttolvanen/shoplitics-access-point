#include "vpnaction.h"

VpnAction::VpnAction(const QMap<QString, QVariant> &actionData) : ApAction(actionData)
{
    m_phase = 1;
}

void VpnAction::run()
{
    if(m_state == Undone || m_state == Paused)
    {
        switch(m_phase)
        {
            case 1:
            {
                /// @todo Start the timer(?)
                /// Start options (nonblock):
                /// 1. QProcess stack or heap startDetached
                /// 2. system() call with '&' run in bg

                /// Create process object
                QProcess programmer;
                if(!programmer.startDetached("openvpn", "/etc/openvpn/client.conf"))
                {
                    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. VpnAction, failed to start openvpn";
                    if(actionFailed("VpnAction, failed to start openvpn"))
                    {
                        /// Try again
                        pauseAction();
                    }
                }
                else
                {
                    m_state = Paused;
                    phaseDone();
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
