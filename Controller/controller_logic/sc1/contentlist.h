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

    QList<ContentPacket> getPackets(quint16 minSerialNo, int count, bool *skip);
    UploadContentAction *getAction(quint16 minSerialNo, int count, bool *skip);

//    /// Should this be public at all? (How else can the Core unlock it after the actions are done?)
//    void unlockContent();

    void deleteObsoleteContent(QList<quint16> activeRevisions);

    quint16 nextPacketRevision(quint16 revnum) const;

//private slots:
//    void addPendingContent();

signals:
    void newContentAdded();
//    void contentUnlocked();

private:
//    bool m_contentLocked;
    /// Key is packet serial number, value is a ContentPacket
    /// @note Would probably be better if we just used a preallocated array/QList here instead of the QMap?
    QMap<quint16, ContentPacket*> m_contentData;
    /// Used to store new content temporarily when the m_contentData is locked
//    QList<QMap<quint16, ContentPacket*> > m_tempNewContent;

    quint16 m_latestRevNum;     /// Used to store the "highest" revision number of the received content
//    quint16 m_currentRevNum;    /// Used to store the revision number of the first new/unsent content packet, when m_currentRevNum == m_latestRevNum all new contents have been sent

//    bool m_newContentReceived;  /// true when m_currentSerNum < m_latestSerNum, false when m_currentSerNum == m_latestSerNum
};

#endif // CONTENTLIST_H
