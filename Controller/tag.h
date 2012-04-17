#ifndef TAG_H
#define TAG_H

#include <QQueue>
#include "action.h"
#include "dash7endpointinterface.h"
#include "basiccommunicationinterface.h"

class Tag : public QObject
{
    Q_OBJECT
public:
    Tag(quint64 uid, com::agaidi::DASH7Endpoint *endpoint, com::agaidi::BasicCommunication *comm);

public slots:
    /// Adds a new Action to the Tag's Action list.
    /// @return Returns true if action is added successfully, if there already is an Action with the same action ID returns false
    bool addNewAction(Action *action);

//    bool hasUndoneActions() const;

//    Action* pendingAction();
//    bool hasAction(const QString &actionID);

    void actionHandler();
    /// This is connected to an Action's action done signal. It emits the deleteActionFromBackend signal and calls the actionHandler method
    void actionDone(const QString &actionID);
    /// This is called when a done action has been deleted in the backend
    bool removeDoneAction(QString actionID);

signals:
    /// Used to inform backend communication handler that an action should be deleted in the backend
    void deleteActionFromBackend(const QString &actionID);

private:
    quint64 m_uid;
    /// Used to store tag's actions (both done & undone)
    /// @todo Undone actions should be deleted automatically but if there is an error somewhere in the backend communication some might get stuck here.
    /// @todo This means we should periodically check this queue for done actions and emit the actionDone signal on them just in case
    QQueue<Action*> m_actionQueue;
    /// Pointers to dbus interface objects
    com::agaidi::DASH7Endpoint *m_endpoint;
    com::agaidi::BasicCommunication *m_comm;
};

#endif // TAG_H
