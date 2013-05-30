#ifndef TAG_H
#define TAG_H

#include "controller_conf.h"
#include <QQueue>
#include "actions/clientaction.h"
#include "actions/contentactions.h"


class Tag : public QObject
{
    Q_OBJECT
public:
    Tag(const QString &uid);

    float getVoltageBase() const
    {
        return m_voltageBase;
    }

    void setVoltageBase(const float voltage)
    {
        m_voltageBase = voltage;
    }

    const QString &uid() const
    {
        return m_uid;
    }

    const QString vid() const
    {
        return m_uid.left(2) + m_uid.right(2);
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

    QDateTime lastSeen() const
    {
        return m_lastSeen;
    }

public slots:
    void wasDetected()
    {
        m_lastSeen = QDateTime::currentDateTimeUtc();
    }

    void wasDetected(const QDateTime &time)
    {
        m_lastSeen = time;
    }

protected:
    QString m_uid;
    /// The tag's battery voltage base value (max voltage / 0xFF). Used when calculating current battery voltage from received value
    /// @todo Should this be static? Do we have Tags/devices with different voltages? And if we do should we have separate classes for them?
    float m_voltageBase;

    QDateTime m_lastSeen;

    /// Display size
    quint16 m_displayHeight;
    quint16 m_displayWidth;
    /// @todo Add other tag parameters like display pixel depth, max image count etc...?
};

class SCTag : public Tag
{
    Q_OBJECT
public:
    SCTag(const QString &uid);
    SCTag(const QString &uid, int revNum, int location, int screen);

public slots:
    void setCurrentRevision(int revNum)
    {
        m_currentRevNum = revNum;
    }

    int currentRevision() const
    {
        return m_currentRevNum;
    }

    void setCurrentLocation(int location)
    {
        m_currentLocation = location;
    }

    int currentLocation() const
    {
        return m_currentLocation;
    }

    void setCurrentScreen(int screen)
    {
        m_currentScreen = screen;
    }

    int currentScreen() const
    {
        return m_currentScreen;
    }

    QDateTime latestStatusReport() const
    {
        return m_latestStatusReport;
    }

public slots:
    void statusReported()
    {
        m_latestStatusReport = QDateTime::currentDateTimeUtc();
    }

    void statusReported(const QDateTime &time)
    {
        m_latestStatusReport = time;
    }

protected:
    int m_currentRevNum;
    int m_currentLocation;
    int m_currentScreen;

    QDateTime m_latestStatusReport;
};

class ESTag : public Tag
{
    Q_OBJECT
public:
    ESTag(const QString &uid);

public slots:
    /// Adds a new Action to the Tag's Action list.
    /// @return Returns true if action is added successfully, if there already is an Action with the same action ID returns false
    bool addNewAction(ClientAction *action);

    bool addNewPriorityAction(ClientAction *action);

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
    /// Used to store tag's actions (both done & undone)
    /// @todo Undone actions should get deleted automatically but if there is an error somewhere in the backend communication some might get stuck here.
    /// @todo This means we should periodically check this queue for done actions and emit the actionDone signal on them just in case
    /// We use a QMap instead of QQueue because then we can insert the Actions in an arbitary order and they are guaranteed to be in order when iterated
    QMap<QString, ClientAction*> m_actionQueue;
    QQueue<ClientAction *> m_priorityActionQueue; /// Used to store important Actions that are meant to be run before the "normal" Actions

    /// A pointer to the currently running Action
    Action *m_currentAction;

};

#endif // TAG_H
