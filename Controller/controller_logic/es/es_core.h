#ifndef ES_CORE_H
#define ES_CORE_H

#include <QLinkedList>
#include "controllercore.h"
#include "actions/contentactions.h"

class ES_Core : public ControllerCore
{
    Q_OBJECT
public:
    explicit ES_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, QString apID, QObject *parent = 0);

    explicit ES_Core(BasicCommunicationAdaptor *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, const QVariantMap &data, QObject *parent = 0);

protected slots:
    /// Handles messages sent from Client
    void messageHandler(const MPipeMessage &receivedMsg);

//    void newActionIDs(QMap<QString,QString>);
    void newActions(const QVariant &actionsJSON);
//    void newAction(const QVariant &actionJSON);
    /// A list of tags associated with this AP
    void newTags(const QVariant &tagsJSON);

    bool newContent(const QVariant &/*content*/) {return false;}
    /// AP Action handler
//    void actionHandler();

    /// Checks if there is an action handler running (Tag or AP) and if there isn't starts one
    void startHandler();

    virtual void actionDone(const QString &actionID);

    void clearCurrentTarget(const QString &targetID);

    void tagCommunicationTimeout();

    void saveControllerData() const;

private:
    /// Used to store pointers to the Tag object's of this AP
    /// When a Tag has executed an Action it is moved to the end of the list so other Tags will have a better chance of getting their Actions to run
    /// @note All new Tags MUST be added both to this list and the m_tags QHash!
    QLinkedList<Tag*> m_tagList;

    /// Used to store the ID of the target that the Controller is currently communicating with (AP/Tag ID)
    /// Must be cleared when there is no ongoing communication
    QString m_IDOfCurrentTarget;

    /// A table of timers. Used to determine if there hasn't been any communication with a tag for a while.
    /// When a timer times out we do an ISFB Query to read the voltage value of the Tag
    QHash<QTimer*, QString> m_timerTable;
    int m_tagTimeoutValue;


//    bool tempActionTableContainsAction(const QString &actionID, const QString &targetID);

//    /// Used to temporarily store actions that are related (e.g. All UploadContentActions for a single image) until they have all been downloaded from the backend
//    /// @note Feels kind of strange to have two different tag keyed hash tables here in the Core, should each (TT_)Tag have its own tempActionList which the Core can operate instead?
//    QHash<QString,           /// TagID
////        QQueue<
//            QQueue<Action*>  /// ActionQueue
////        >
//    > m_tempTagActionTable;
};

#endif // ES_CORE_H
