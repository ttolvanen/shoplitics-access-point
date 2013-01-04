#include "beaconactions.h"


ResetBeaconAction::ResetBeaconAction(const QMap<QString, QVariant> &action) : Action(action)
{
    m_state = 1;
    m_syncTrain = false;
}

void ResetBeaconAction::run()
{
    switch(m_state)
    {
        case 1:
        m_comm->unicastFastShellCommand(m_targetID.toULongLong(0, 16), Client::ResetBeaconPort, Client::ResetBeaconPort, QByteArray(), m_syncTrain, false);
        /// Don't wait for a response, decrement the state immediately
        m_state--;
        this->run();
        break;

        case 0:
        /// Action done, inform owning object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. ResetBeaconAction in an unknown state!";
        break;
    }
}
