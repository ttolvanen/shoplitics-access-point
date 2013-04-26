#include "beaconactions.h"


ResetBeaconAction::ResetBeaconAction(const QMap<QString, QVariant> &action) : Action(action)
{
    m_state = 1;
    m_syncTrain = false;
}

void ResetBeaconAction::run()
{
    if(m_waitingForResponse) return;
    switch(m_state)
    {
        case 1:
        {
            QObject::connect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)), Qt::UniqueConnection);
            QObject::connect(m_comm, SIGNAL(shellCommandResult(QString,uchar,uchar,uchar,QByteArray)), this, SLOT(basicCommunicationShellCommandResult(QString,uchar,uchar,uchar,QByteArray)), Qt::UniqueConnection);

            m_comm->setDialogResponseTimeout(200);
            m_comm->setSessionTimeout(220);
            m_comm->setClientResponseTimeout(250);
            m_comm->setFrameControlFlags(32);
            m_comm->setFrameControlFlagMask(32);

            QString vid = m_targetID.left(2) + m_targetID.right(2);
            m_comm->unicastFastShellCommand(vid/*m_targetID.toULongLong(0, 16)*/, Client::ResetBeaconPort, Client::ResetBeaconPort, QByteArray(), m_syncTrain, true);
    //        /// Don't wait for a response, decrement the state immediately
    //        m_state--;
    //        this->run();
            m_waitingForResponse = true;
            m_actionTimer.start(1000);
        }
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

void ResetBeaconAction::basicCommunicationShellCommandResult(const QString &tagID, uchar rssi, uchar sourcePort, uchar destinationPort, const QByteArray &data)
{
    Q_UNUSED(rssi);
    Q_UNUSED(data);
    /// Check tagID
    if(tagID != (m_targetID.left(2) + m_targetID.right(2)))   /// VID
    {
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "WARNING: Shell command response received from different tag than expected. ID:" << m_targetID.toULongLong(0, 16);
        /// Can we just ignore this?
        return;
    }

    m_actionTimer.stop();
//    m_comm->disconnectCallbacks(this);
    QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)));
    QObject::disconnect(m_comm, SIGNAL(shellCommandResult(QString,uchar,uchar,uchar,QByteArray)), this, SLOT(basicCommunicationShellCommandResult(QString,uchar,uchar,uchar,QByteArray)));
    m_waitingForResponse = false;
    resetRadioFailCounter();
    /// Send rssi data to backend
//    emit uploadRSSI(QString::number(tagID, 16).toUpper(), (qint8)rssi);

    /// Check source-/destination ports
    if(sourcePort == destinationPort)
    {
        this->stateDone();
    }
    else
    {
        if(incrementFailCounter(""))
        {
//            this->run();
        }
    }
}

void ResetBeaconAction::basicCommunicationError(Client::ErrorCode errorCode)  /// errorCode == Client::ErrorCode
{
    m_actionTimer.stop();

    QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)));
    QObject::disconnect(m_comm, SIGNAL(shellCommandResult(QString,uchar,uchar,uchar,QByteArray)), this, SLOT(basicCommunicationShellCommandResult(QString,uchar,uchar,uchar,QByteArray)));
    m_waitingForResponse = false;


    /// check errorCode
    if(errorCode == Client::Timeout)
    {
        /// We need to send the synctrain again if there was an error
        /// @obsolete this is now done in the incrementFailCounter method when needed
//        if(m_syncTrain) m_running = false;
//        m_currentPktNum = 0;
    }

    qDebug() << "basicCommunicationError Error code:" << errorCode;
    if(incrementRadioFailCounter())
    {
//        this->run();
    }
}
