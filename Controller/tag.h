#ifndef TAG_H
#define TAG_H

#include "controller_conf.h"
#include <QQueue>
#include "actions/action.h"
#include "actions/contentactions.h"
#include "dash7endpoint.h"
#include "dash7client.h"
#include "basiccommunication.h"
#include "displaydevice.h"

class Tag : public QObject
{
    Q_OBJECT
public:
    Tag(const QString &uid, DASH7Endpoint *endpoint, BasicCommunication *comm, DASH7Client *client, DASH7Server *server, DisplayDevice *display);

    float getVoltageBase() const
    {
        return m_voltageBase;
    }

    void setVoltageBase(const float voltage)
    {
        m_voltageBase = voltage;
    }

    const QString &ID() const
    {
        return m_uid;
    }


    bool operator==(const Tag &other)
    {
        /// Tag ID's should always be unique so we shouldn't have to check other parameters
        if(this->m_uid == other.m_uid)
        {
            return true;
        }
        else
        {
            return false;
        }
    }

public slots:


    /// Adds a new Action to the Tag's Action list.
    /// @return Returns true if action is added successfully, if there already is an Action with the same action ID returns false
    bool addNewAction(Action *action);

    bool addNewPriorityAction(Action *action);

    bool hasUndoneActions() const;

    bool hasAction(const QString &actionID);

    virtual void actionHandler();
    /// This is connected to an Action's action done signal. It emits the deleteActionFromBackend signal and calls the actionHandler method
    void actionDone(const QString &actionID, bool local);
    /// This is connected to an Action's actionFailed signal. It clears the m_currentAction pointer and informs the backend
    /// @todo We should do more than just clear the m_currentAction, because now the same action will just be run again next time
    void actionFailed(const QString &actionID, bool local, const QString &failMessage, const QString &actionDetails);
    /// This is called when a done action has been deleted in the backend
    bool removeDoneAction(const QString &actionID);

protected slots:
    /// Connected to a signal in Actions that can receive Tag status data (Voltage)
    void newRawTagStatus(qint8 rssi, qint16 rawVoltage = -1);

signals:
    /// Used to the core that an action should be deleted in the backend
    void deleteActionFromBackend(const QString &actionID);
    /// Clear the core's current target ID
    void releaseCore(const QString &action);
    /// Used to inform Core about action events, so they can be logged to the backend
    void tagEvent(const QString &targetID, Client::EventType eventType, const QString &message, const QString &details);

    /// Used to inform core/backend of the tag's status information
    void updateTagStatus(const QString &tagID, qint8 rssi, float voltage);
    void updateTagRSSI(const QString &tagID, qint8 rssi);

protected:
    QString m_uid;
    /// Used to store tag's actions (both done & undone)
    /// @todo Undone actions should get deleted automatically but if there is an error somewhere in the backend communication some might get stuck here.
    /// @todo This means we should periodically check this queue for done actions and emit the actionDone signal on them just in case
    /// We use a QMap instead of QQueue because then we can insert the Actions in an arbitary order and they are guaranteed to be in order when iterated
    QMap<QString, Action*> m_actionQueue;
    QQueue<Action *> m_priorityActionQueue; /// Used to store important Actions that are meant to be run before the "normal" Actions

    /// A pointer to the currently running Action
    Action *m_currentAction;

    /// The tag's battery voltage base value (max voltage / 0xFF). Used when calculating current battery voltage from received value
    float m_voltageBase;
    /// Display size
    quint16 m_displayHeight;
    quint16 m_displayWidth;
    /// @todo Add other tag parameters like display pixel depth, max image count etc...?


    /// Pointers to Client objects
    BasicCommunicationAdaptor *m_comm;
    DASH7Client        *m_client;
    DASH7Endpoint      *m_endpoint;
    DASH7Server        *m_server;
    DisplayDevice      *m_display;
};

#endif // TAG_H
