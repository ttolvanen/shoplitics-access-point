#ifndef CONTROLLERCORE_H
#define CONTROLLERCORE_H

#include "controller_conf.h"
#include <QObject>
#include <QTimer>
#include "backendrestconnection.h"
#include "common.h"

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
//    void newActionsToClientHandler(const QVariant &json);
    void deleteTagAction(const QString &actionID);

public slots:
    /// REST response slots
    /// Response to getAPSettings signal
    void setAPSettings(/*settings*/);
    /// Response to getActionQueue signal
//    void newActionList(QList<Action*>);
    /// Response to deleteAction signal, emits deleteTagAction
    void actionDeletedFromBackend(const QString &actionID);

    /// Connected to client handler's deleteActionFromBackend signal. Calls the deleteAPAction method of the BackendRESTConnection class with the given actionID
    void actionDone(const QString &actionID);

    /// Calls the getAPSettings method of the BackendRESTConnection class with this AP's ID.
    /// It is connected to m_startupTimer's timeout signal.
    /// It is used during startup to get AP settings from backend.
    void getSettings();

    /// Backend communication slot. Connected to m_backendTimer's timeout slot.
    /// Periodically tries to delete undeleted actions from the backend and then asks for new actions
    void backendCommunication();


private:
    quint64 m_apID;
    bool m_setupDone;
    /// @todo Do we need separate timers for these jobs?
    /// Used during program startup to retry getting the AP settings if the first request times out
    QTimer *m_startupTimer;
    /// Used to time backend communication (deleting done jobs & getting new ones)
    QTimer *m_backendTimer;

    /// Used to store id's of done Actions that we failed to delete from the backend.
    QList<QString> m_doneActionsList;

    /// Pointer to the Backend REST Connection object
    BackendRESTConnection *m_backend;
};

#endif // CONTROLLERCORE_H
