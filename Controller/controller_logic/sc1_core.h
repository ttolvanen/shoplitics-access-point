#ifndef SC1_CONTROLLERLOGIC_H
#define SC1_CONTROLLERLOGIC_H

#include <QObject>
#include "controllercore.h"
#include "actions/contentactions.h"

class SC1_Core : public ControllerCore
{
    Q_OBJECT
public:
//    ControllerLogic(){}
    explicit SC1_Core(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, quint64 apID, QObject *parent = 0);
    
//signals:
//    void getContent(quint64 apID);
    
public slots:
    /// Handles messages sent from Client (mostly AoF & TX Done messages)
    void messageHandler(const MPipeMessage &receivedMsg);


    void newActions(const QVariant &actionsJSON);
    void newAction(const QVariant &actionJSON){};

    /// AP Action handler
    void actionHandler(Action *action);

    void newContent(QVariant content);

    void newRules(QVariant rules);


private slots:
    void attElapsed();

private:

//    bool constructAction(, Action *action);

//    QTimer *m_attTimer;
    int m_att;  /// @todo Do we need this separate int or can we just use the interval property of the m_attTimer?

    /// Used to calculate how many AP actions can be run back to back
    quint8 m_currentActionCount;

//    /// A map containing the current Tag content data as "targetless" ContentUploadActions
//    QMap<Client::ContentDataType, QMap<quint8, QList<ContentUploadAction*> > m_contentData;
    /// Key is serial number, value is a "targetless" ContentUploadAction
    QMap<quint16, ContentUploadAction*> m_contentData;
};

//class ContentList
//{

//private:
//    /// Key is serial number, value is a "targetless" ContentUploadAction
//    QMap<quint16, ContentUploadAction*> m_contentData;
//};

#endif // SC1_CONTROLLERLOGIC_H
