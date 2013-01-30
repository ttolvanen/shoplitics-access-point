#ifndef CONTENTLIST_H
#define CONTENTLIST_H

#include <QObject>
#include "actions/contentactions.h"


class ContentList : public QObject
{
    Q_OBJECT
public:
    explicit ContentList(QObject *parent = 0);
    ContentList(QVariantMap map);

    quint16 latestRevision()
    {
//        return m_latestRevNum;
        if(m_contentPackets.isEmpty()) return 0;
        else return m_contentPackets.keys().last();
    }

    QVariantMap toMap() const;

public slots:
    bool addContent(QMap<quint16, ContentPacket*> &newContentPackets);
//    void addContent(QVariant contentData);

    QList<ContentPacket> getPackets(quint16 fromRevNo, int count, bool *skip);
    UploadContentAction *getAction(quint16 fromRevNo, int count, bool *skip);


    void deleteObsoleteContent(QList<quint16> activeRevisions);

//    quint16 nextPacketRevision(quint16 revnum) const;

    void clear();

signals:
    void newContentAdded();

private:
    /// Key is packet serial number, value is a ContentPacket
    /// @note Would probably be better if we just used a preallocated array/QList here instead of the QMap?
    QMap<quint16, ContentPacket*> m_contentPackets;

//    quint16 m_latestRevNum;     /// Used to store the "highest" revision number of the received content
//    quint16 *m_latestRevNum;
};

#endif // CONTENTLIST_H
