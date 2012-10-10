#ifndef CONTENTLIST_H
#define CONTENTLIST_H

#include <QObject>
#include "actions/contentactions.h"


class ContentList : public QObject
{
    Q_OBJECT
public:
    explicit ContentList(QObject *parent = 0);

    quint16 highestRevision()
    {
        return m_latestRevNum;
    }

public slots:
    void addContent(QMap<quint16, ContentPacket*> &contentData);
    void addContent(QVariant contentData);

    QList<ContentPacket> getPackets(quint16 minRevNo, int count, bool *skip);
    UploadContentAction *getAction(quint16 minSerialNo, int count, bool *skip);


    void deleteObsoleteContent(QList<quint16> activeRevisions);

    quint16 nextPacketRevision(quint16 revnum) const;

signals:
    void newContentAdded();

private:
    /// Key is packet serial number, value is a ContentPacket
    /// @note Would probably be better if we just used a preallocated array/QList here instead of the QMap?
    QMap<quint16, ContentPacket*> m_contentData;

    quint16 m_latestRevNum;     /// Used to store the "highest" revision number of the received content
};

#endif // CONTENTLIST_H
