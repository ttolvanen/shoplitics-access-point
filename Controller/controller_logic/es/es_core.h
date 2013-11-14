#ifndef ES_CORE_H
#define ES_CORE_H

#include <QLinkedList>
#include "controllercore.h"
#include "actions/isfbaction.h"
#include "actions/contentactions.h"

class ES_Core : public ControllerCore
{
    Q_OBJECT
public:
    explicit ES_Core(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend, QString apID, QObject *parent = 0);

    explicit ES_Core(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRestConnection *backend, const QVariantMap &data, QObject *parent = 0);

protected slots:
    void backendResponseHandler(BackendRestConnection::RestRequestType requestType, QVariant responseData);
    /// Handles messages sent from Client
    void messageHandler(const MPipeMessage &receivedMsg);

    void newActions(const QVariant &actionsJSON);
    /// A list of tags associated with this AP
    void newTags(const QVariant &tagsJSON);

    bool newContent(const QVariant &/*content*/) {return false;}

    /// Checks if there is an action handler running (Tag or AP) and if there isn't starts one
    void startHandler();

    virtual void actionDone(const QString &actionId);

    void clearCurrentTarget(const QString &targetID);

    void tagCommunicationTimeout();

    void saveControllerData() const;
    QVariantMap toMap() const;

    void actionDeletedFromBackend(const QString &actionID);
private:
    /// Used to store all the tags that are in this AP's area (Key is tag id, value is a pointer to a Tag object)
    QHash<QString, ESTag*> m_tags;

    /// Used to store pointers to the Tag object's of this AP
    /// When a Tag has executed an Action it is moved to the end of the list so other Tags will have a better chance of getting their Actions to run
    /// @note All new Tags MUST be added both to this list and the m_tags QHash!
    QLinkedList<ESTag*> m_tagList;

    /// Used to store the ID of the target that the Controller is currently communicating with (AP/Tag ID)
    /// Must be cleared when there is no ongoing communication
    QString m_IDOfCurrentTarget;

    /// A table of timers. Used to determine if there hasn't been any communication with a tag for a while.
    /// When a timer times out we do an ISFB Query to read the voltage value of the Tag
    QHash<QTimer*, QString> m_timerTable;
    int m_tagTimeoutValue;
};

#endif // ES_CORE_H
