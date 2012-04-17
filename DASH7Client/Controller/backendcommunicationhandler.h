#ifndef CONTROLLERCORE_H
#define CONTROLLERCORE_H

#include <QObject>
#include <QTimer>
#include "backendrestconnection.h"

/** @note This whole class might be obsolete. All it does now is forward Actions between BackendRESTConnection & ClientCommunicationHandler.
  *       The timers and a lot of other stuff that is planned for this class could probably be done in BackendRESTConnection?
  */


class BackendCommunicationHandler : public QObject
{
    Q_OBJECT
public:
    explicit BackendCommunicationHandler(QObject *parent = 0);
    explicit BackendCommunicationHandler(quint64 apID, BackendRESTConnection *backend, QObject *parent = 0);

signals:
    /// REST query signals
//    void getAPSettings(quint64 apID);
//    void putAPSettings(quint64 apID, const QByteArray &settings);
//    void getActionList(quint64 apID);
//    void deleteAPAction(quint64 apID, QString actionID);

    /// Client communication handler signals
//    void newActionsToClientHandler(QList<Action*>);
    void newActionsToClientHandler(const QVariant &json);
    void actionDeletedFromBackend(const QString &actionID);

public slots:
    /// REST response slots
    /// Response to getAPSettings signal
    void setAPSettings(/*settings*/);
    /// Response to getActionQueue signal
//    void newActionList(QList<Action*>);
    /// Response to deleteAction signal
//    void actionDeletedFromBackend(QString actionID);

    /// Response to client handler's actionDone signal, emits the deleteAPAction signal
    void actionDone(QString actionID);

    /// Emits the getAPSettings signal. It is connected to m_startupTimer's timeout signal. It is used during startup to get AP settings from backend.
    void getSettings();

    /// Backend communication slot. Connected to m_backendTimer's timeout slot.
    /// Periodically sends pending data to BE and then asks for new actions
    void backendCommunication();

    /// Handles the currently pending action
//    void actionHandler();

private:
    quint64 m_apID;
    bool m_setupDone;
    /// @todo Do we need separate timers for these jobs?
    /// Used during program startup to retry getting the AP settings if the first request times out
    QTimer *m_startupTimer;
    /// Used to time backend communication (deleting done jobs & getting new ones)
    QTimer *m_backendTimer;

    /// Used to store done Actions. Key is the Action ID & the value is a pointer to the Action object
    /// @note Not used at the moment,will probably be used in the future to temporarily store Actions that we failed to delete from the backend
    QHash<QString, Action*> m_DoneActionsList;

    /// Pointer to the Backend REST Connection object
    BackendRESTConnection *m_backend;
};

#endif // CONTROLLERCORE_H
