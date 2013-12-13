/// ======================================================================
///
/// Copyright (C) 2013, Agaidi Oy
/// All Rights Reserved
///
/// =======================================================================
///
/// @file       action.h
/// @author     Matti Nordström / AGAIDI Oy
/// @version    V1.1
/// @date       30 April 2013
/// @brief      Action base class(es)
/// @ingroup    Action
///
/// =======================================================================

#ifndef ACTION_H
#define ACTION_H

#include <QFile>
#include <QProcess>
#include <QMap>
#include <QTimer>
#include <QVariant>
#include <QTime>
#include <QDebug>

#include "mpipemessage.h"
#include "common.h"

#define DEFAULT_ACTION_TIMEOUT 5000

class Action : public QObject
{
    Q_OBJECT
public:
    enum State
    {
        Undone  = 0,
        Running = 1,
        Paused  = 2,
        Done    = 3,
        Failed  = 4
    };

    enum Type
    {
        GetAPParametersActionType = 0,
        IsfbActionType            = 1,
        ContentActionType         = 2,
        VpnActionType             = 3,
        APFirmwareActionType      = 4,
        ResetAPActionType         = 5,
        ResetBeaconActionType     = 6,
        ResetTagActionType        = 7,

        StartRssiMeasurementActionType = 8,

        InvalidType
    };

    virtual ~Action() {}

protected:
    /**
     * @brief This constructor is used to create local Actions, i.e. Actions that were not downloaded from the backend.
     * @param actionId Backend actionIds are (obviously) received from the backend, local IDs should be requested from the QUuid class.
     * @param actionType The type of the Action
     * @param apId The UID of the AP
     * */
    Action(const QString &actionId, Action::Type actionType, const QString &apId);
    /**
     * @brief This constructor is used to create Actions downloaded from the backend & Actions loaded from disk.
     * @param action This QMap contains the parsed JSON data
     */
    Action(const QMap<QString, QVariant> &action); 


public:
    /**
     * @brief Returns the current Action state
     */
    State currentState() const
    {
        return m_state;
    }

    bool isDone() const
    {
        return (m_state == Done || m_state == Failed);
    }

    /**
     * @brief Returns the current Action phase
     */
    int currentPhase() const
    {
        return m_phase;
    }

    int timeoutInterval() const
    {
        return m_actionTimer->interval();
    }

    void setTimeoutInterval(int interval)
    {
        m_actionTimer->setInterval(interval);
    }

    /// @note This is only guaranteed to work for Actions received from the backend where the Ids are unique! Inherited classes should implement their own operator== methods!
    bool operator==(Action const &other)
    {
        return this->m_actionId == other.m_actionId && this->m_actionType == other.m_actionType && this->m_apId == other.m_apId && this->m_local == other.m_local;
    }

    virtual QVariantMap toMap() const;

    QString actionId() const
    {
        return m_actionId;
    }

    Action::Type type() const
    {
        return m_actionType;
    }

    bool isLocal() const
    {
        return m_local;
    }

public slots:
    virtual void run() = 0;

protected slots:
    virtual void actionTimeout();

    bool actionFailed(const QString &failureReason, bool overrideCounter = false);

    void phaseDone()
    {
        if(m_phase > 0) m_phase--;
    }

    /// @todo We should have some check here to make sure we can go to the Paused state!
    void pauseAction()
    {
        m_state = Paused;
        emit actionPaused(this);
    }

    /// BasicCommunication Error callback
    void error(Client::ErrorCode);
signals:
    void logEvent(Client::EventType eventType, const QString &message, const QString &details);

    void actionStarted(Action *action);  ///< Unused atm.
    void actionPaused(Action *action);
    void actionStopped(Action *action);

    /// UI signals
    void rawOutput(const QString &output) const;

protected:
    QString   m_actionId;
    QString   m_apId;
    State     m_state;
    int       m_phase;
    int       m_failureCounter;
    int       m_maxFailCount;
    Type      m_actionType;
    QTimer   *m_actionTimer;
    bool      m_local;  ///< Specifies if this Action is locally created, as opposed to being downloaded from the backend.
};

#endif // ACTION_H
