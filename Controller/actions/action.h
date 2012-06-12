#ifndef ACTION_H
#define ACTION_H

#include "controller_conf.h"
#include <qglobal.h>
#include "common.h"
#include "lzg/datacompressor.h"
#include "interfaces.h"
#include "backendrestconnection.h"
/// @test Used to check if the image was downloaded properly
#include <QImage>

class BackendRESTConnection;

class Action : public QObject
{
    Q_OBJECT
public:
    enum ActionType
    {
        ImageChangeActionType   = 0,
        ISFBWriteActionType     = 1,
        APParameterActionType,

        InvalidType
    };

    Action();
    Action(bool local, quint64 apID, const QString &actionID, const QString &targetID, ActionType actionType);
    Action(const QMap<QString, QVariant> &action);
    Action(const Action &action);

    virtual ~Action(){}




    const QString &actionID() const {return m_actionID;}
    const quint64 &apID() const {return m_apID;}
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


    void actionTimeout()
    {
        /// @todo Should we disconnect the callbacks here also? And if we should then how do we know which callbacks to disconnect? :(
        this->m_running = false;
    }

signals:
    void actionDone(const QString &actionID, bool local);

protected:
    QString m_actionID;
    quint64 m_apID;
    QString m_targetID;
    ActionType m_type;
    bool m_done;
    /// Used to check if the action is running
    bool m_running;
    int  m_state;
    bool m_local;
    bool m_broadcast;

    QTimer m_actionTimer;
//    QByteArray m_data;
};


class ISFBAction : public Action
{
    Q_OBJECT
    /// Write (whole?) ISF file
public:
    ISFBAction();
    ISFBAction(bool local, const QString &targetID, ActionType actionType, quint8 fileID, const QByteArray &data, quint64 apID, const QString &actionID);
    ISFBAction(const QMap<QString, QVariant> &action);

public slots:
    /// BasicCommunication write callback
    void basicCommunicationWriteResult(qulonglong tagID, char rssi, uchar fileID, int errorValue);
    /// BasicCommunication read callback
    void basicCommunicationReadResult(qulonglong tagID, char rssi, uchar fileID, uchar offset, const QByteArray &data);
    /// Action handler
    virtual void run();

    void setInterfaceObjects(com::agaidi::BasicCommunication *comm, com::agaidi::DASH7Client *client, com::agaidi::DASH7Endpoint *endpoint, com::agaidi::DASH7Server *server)
    {
        m_comm = comm;
        m_client = client;
        m_endpoint = endpoint;
        m_server = server;
    }

private:
    QList<QByteArray> m_writeData;
    quint8 m_fileID;
    quint8 m_isfbActionType;

    /// pointers to D-BUS interface objects
    com::agaidi::BasicCommunication *m_comm;
    com::agaidi::DASH7Client *m_client;
    com::agaidi::DASH7Endpoint *m_endpoint;
    com::agaidi::DASH7Server *m_server; /// ?
};


class APParameterAction : public Action
{
    Q_OBJECT
public:
    APParameterAction();
    APParameterAction(const QMap<QString, QVariant> &action);

private:

    /// pointers to D-BUS interface objects
    com::agaidi::BasicCommunication *m_comm;
    com::agaidi::DASH7Client *m_client;
    com::agaidi::DASH7Server *m_server; /// ?
};


#endif // ACTION_H
