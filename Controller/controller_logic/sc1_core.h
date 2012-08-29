#ifndef SC1_CONTROLLERLOGIC_H
#define SC1_CONTROLLERLOGIC_H

#include <QObject>
#include "controllercore.h"
#include "actions/contentactions.h"
#include "contentlist.h"


class SC1_Core : public ControllerCore
{
    Q_OBJECT
public:
    explicit SC1_Core(BasicCommunication *comm, DASH7Endpoint *endpoint, DASH7Client *client,
                      DASH7Server *server, DisplayDevice *disp, BackendRESTConnection *backend, quint64 apID, QObject *parent = 0);

    
public slots:
    /// Handles messages sent from Client (mostly AoF & TX Done messages)
    void messageHandler(const MPipeMessage &receivedMsg);


    virtual void newActions(const QVariant &actionsJSON);
//    void newAction(const QVariant &actionJSON);

    /// AP Action handler
//    virtual void actionHandler();

    virtual void newContent(const QVariant &content);

    virtual void newTags(const QVariant&){}

private slots:
//    void attElapsed();

private:

    int m_att;  /// @todo Do we need this separate int or can we just use the interval property of the m_attTimer?

    /// Used to calculate how many Content chunks can be sent after the att
    quint8 m_maxChunkCount;

//    /// A map containing the current Tag content data as "targetless" ContentUploadActions
//    QMap<Client::ContentDataType, QMap<quint8, QList<ContentUploadAction*> > m_contentData;
//    /// Key is serial number, value is a "targetless" ContentUploadAction
//    QMap<quint16, ContentUploadAction*> m_contentData;
    ContentList m_contentList;

    QList<ContentChunk*> m_tempContentChunks;
    quint32        m_tempLowestSerNum;

    float m_tagVoltageBase;
};


#endif // SC1_CONTROLLERLOGIC_H
