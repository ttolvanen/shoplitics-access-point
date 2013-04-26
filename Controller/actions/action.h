#ifndef ACTION_H
#define ACTION_H

#include "controller_conf.h"
#include <QFile>
#include <QProcess>
#include "common.h"
#include "lzg/datacompressor.h"
#include "basiccommunicationadaptor.h"
#include "dash7client.h"
#include "dash7endpoint.h"
#include "dash7server.h"
#include "displaydevice.h"
#include "backendrestconnection.h"
/// @test Used to check if the image was downloaded properly
//#include <QImage>

#define ACTION_TIMEOUT 5000

class BackendRestConnection;

class Action : public QObject
{
    Q_OBJECT
public:
    enum ActionType
    {
        GetAPParametersActionType = 0,
        ISFBActionType            = 1,
        ContentActionType         = 2,
        OpenVPNActionType         = 3,
        APFirmwareActionType      = 4,
        ResetAPContentActionType  = 5,
        ResetBeaconActionType     = 6,
        ResetTagActionType        = 7,

        InvalidType
    };

    Action();
    Action(ActionType actionType);
    Action(bool local, const QString &apID, const QString &actionID, const QString &targetID, ActionType actionType);
    Action(bool local, const QString &apID, const QString &actionID, ActionType actionType);
    Action(const QMap<QString, QVariant> &action);
//    Action(const Action &action);

    virtual ~Action(){}

    virtual QVariantMap toMap() const;

    const QString &actionID() const {return m_actionID;}
    const QString &apID() const {return m_apID;}
    const QString &targetID() const {return m_targetID;}
    const ActionType &type() const {return m_type;}
    bool isDone() const { return m_done; }
    void setDone(bool state) { m_done = state; }
    bool local() const { return m_local; }
    void setLocal(const bool state) { m_local = state; }
    bool broadcast() const { return m_broadcast; }
    void setBroadcast(const bool state) { m_broadcast = state; }
//    void setLocal(bool state) { m_local = state; }


    bool operator==(Action const &other)
    {
        /// Action ID's should always be unique so we shouldn't have to check other parameters(?!) (like apID or targetID)
        if(this->m_actionID == other.m_actionID)
        {
            return true;
        }
        else
        {
            return false;
        }
    }

public slots:

    virtual void run()
    {
        /// Action is done, set m_done variable and emit actionDone signal to inform the Tag object
        m_done = true;
        emit actionDone(m_actionID, m_local);
    }

    /// This should be called every time a Action "state" has been successfully executed
    void stateDone()
    {
        m_state--;
        this->run();
    }


    virtual void actionTimeout()
    {
        /// Disconnect ALL callbacks
//        m_comm->disconnectCallbacks(this);
//        m_client->disconnectCallbacks(this);
//        m_display->disconnectCallbacks(this);
//        m_endpoint->disconnectCallbacks(this);

        this->m_waitingForResponse = false;
        if(incrementRadioFailCounter())
        {
            this->run();
        }
    }

    bool isSyncTrainEnabled() const
    {
        return m_syncTrain;
    }

    void setSyncTrain(const bool state)
    {
        m_syncTrain = state;
    }

    void setInterfaceObjects(BasicCommunicationAdaptor *comm, DASH7Client *client, DASH7Endpoint *endpoint, DisplayDevice *display, DASH7Server *server)
    {
        m_comm = comm;
        m_client = client;
        m_endpoint = endpoint;
        m_display = display;
        m_server = server;
    }

    void setActionDetails(const QString &details)
    {
        m_actionDetails = details;
    }

    const QString &actionDetails()
    {
        return m_actionDetails;
    }

protected slots:
    void basicCommunicationError(Client::ErrorCode errorCode);
    bool incrementFailCounter(QString failReason)
    {
        if(++m_failCounter > 5)
        {
            /// inform owning object (Tag/Core) of failure and reset the counter
            emit actionFailed(m_actionID, m_local, failReason, m_actionDetails);
            //resetFailCounter();
            /// Failed Actions are now logged & the deleted from the backend. Therefore we set m_done to true here.
            m_done = true;
            return false;
        }
        else
        {
            return true;
        }
    }

    void resetFailCounter()
    {
        m_failCounter = 0;
    }

    bool incrementRadioFailCounter()
    {
        /// If the radio communication failed on the first try or it has failed a few times reset the m_running variable so we'll send the synctrain on the next try
        if(m_radioFailCounter == 0)
        {
            m_running = false;
        }
        else if(++m_radioFailCounter > 3)
        {
            m_running = false;
        }
        /// Also on every third radio fail we increment the main fail counter
        if(m_radioFailCounter % 3 == 0)
        {
            return incrementFailCounter("Radio communication fail");
        }
        else return true;
    }

    void resetRadioFailCounter()
    {
        m_failCounter = 0;
    }

//    /// dummy callback slots to eliminate error messages when connecting callbacks
//    virtual void basicCommunicationInventoryResult(QDBusVariant) {qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Dummy callback called!";}
//    virtual void basicCommunicationShellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray) {qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Dummy callback called!";}
//    virtual void basicCommunicationReadResult(qulonglong,uchar,uchar,uchar,QByteArray) {qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Dummy callback called!";}
//    virtual void basicCommunicationWriteResult(qulonglong,uchar,uchar,int) {qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Dummy callback called!";}
//    virtual void basicCommunicationMessageSent(bool) {qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: Dummy callback called!";}

signals:
    void actionDone(const QString &actionID, bool local);
    void uploadRSSI(qint8 rssi);
    void uploadRawStatus(qint8 rssi, qint16 voltage);
    void readResult(quint8 fileID, const QByteArray &data); /// @todo Add Tag ID?
    void actionFailed(const QString &actionID, bool local, const QString &message, const QString &details);

protected:
    QString m_actionID;
    QString m_apID;
    QString m_targetID;
    ActionType m_type;
    QString m_actionDetails;
    bool m_done;
    bool m_waitingForResponse;  /// Used to check if we are waiting for a response to a sent message
    int  m_state;
    bool m_local;
    bool m_broadcast;
    bool m_running;             /// Used to check if we need to send synctrain before a message or not
    bool m_syncTrain;
    quint16 m_syncTrainLength;

    QTimer m_actionTimer;

    quint8 m_radioFailCounter;  /// Used to count radio communication fails
    quint8 m_failCounter;       /// Used to count the times the Action has failed

    /// pointers to Client objects
    BasicCommunicationAdaptor *m_comm;
    DASH7Client *m_client;
    DASH7Endpoint *m_endpoint;
    DisplayDevice *m_display;
    DASH7Server *m_server;
//    QByteArray m_data;
};


class ISFBAction : public Action
{
    Q_OBJECT
    /// Write a whole ISF file
    /// @todo remove the support for several writes/reads in one Action
public:
    ISFBAction();
    ISFBAction(const QString &actionID, const QString &targetID, const quint8 fileId, const QByteArray &data, quint8 isfbActionType);
    ISFBAction(bool local, const QString &apID, const QString &actionID, const quint8 fileId, const QByteArray &data, quint8 isfbActionType);
    ISFBAction(bool local, const QString &apID, const QString &actionID, const QString &targetID, const quint8 fileId, const QByteArray &data, quint8 isfbActionType);
    ISFBAction(const QMap<QString, QVariant> &action);

    QVariantMap toMap() const;
public slots:
    /// DBus callbacks
    /// BasicCommunication write callback
    virtual void basicCommunicationWriteResult(qulonglong tagID, uchar rssi, uchar fileID, int errorValue);
    /// BasicCommunication read callback
    virtual void basicCommunicationReadResult(qulonglong tagID, uchar rssi, uchar fileId, uchar offset, const QByteArray &data);
    /// Action handler
    virtual void run();

//    void setInterfaceObjects(com::agaidi::BasicCommunication *comm, com::agaidi::DASH7Client *client, com::agaidi::DASH7Endpoint *endpoint, com::agaidi::DASH7Server *server)
//    {
//        m_comm = comm;
//        m_client = client;
//        m_endpoint = endpoint;
//        m_server = server;
//    }

    void setRemote(const bool state = true)
    {
        m_remote = state;
    }

    bool isRemote() const
    {
        return m_remote;
    }

//    virtual void actionTimeout()
//    {
//        /// Disconnect all(?) callbacks
//        m_comm->disconnectCallbacks(this);
////        m_client->disconnectCallbacks(this);
//        m_endpoint->disconnectCallbacks(this);
////        m_server->disconnectCallbacks(this);
//        /// Call base class timeout slot
//        Action::actionTimeout();
//    }

protected:

//    QMap<quint8, QByteArray> m_data;
    QByteArray m_data;
    quint8 m_fileId;
    quint8 m_isfbActionType;
    bool m_remote;
};


class APFirmwareAction : public Action
{
    Q_OBJECT
public:
    APFirmwareAction();
    APFirmwareAction(const QMap<QString, QVariant> &action);

    virtual QVariantMap toMap() const;

    const QString &firmwareType() const
    {
        return m_firmwareType;
    }

signals:
    void saveAndReboot();

public slots:
    /// Action handler
    virtual void run();
//    virtual void actionTimeout()
//    {
//        /// Disconnect all(?) callbacks
//        m_comm->disconnectCallbacks(this);
////        m_client->disconnectCallbacks(this);
////        m_server->disconnectCallbacks(this);
//        /// Call base class timeout slot
//        Action::actionTimeout();
//    }


private:
    QByteArray m_firmwareData;
    QString m_firmwareType;     /// @todo Change this into a bool or enum?
    QString m_firmwareVersion;
};

//class APParametersAction : public Action
//{
//    Q_OBJECT
//public:
//    APParametersAction();
//    APParametersAction(const QMap<QString, QVariant> &action);

//private:
//};

#endif // ACTION_H
