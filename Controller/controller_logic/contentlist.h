#ifndef CONTENTLIST_H
#define CONTENTLIST_H

#include <QObject>
#include "actions/contentactions.h"


class ContentList : public QObject
{
    Q_OBJECT
public:
    explicit ContentList(QObject *parent = 0);

    quint16 currentSerialNumber()
    {
        return m_currentSerNum;
    }

public slots:
    void addContent(QMap<quint16, ContentChunk*> &contentData);
    void addContent(QVariant contentData);

    QList<ContentChunk> getChunks(quint16 minSerialNo, int count);
    UploadContentAction *getAction(quint16 minSerialNo, int count);

    /// Should this be public at all? (How else can the Core unlock it after the actions are done?)
    void unlockContent();

//private slots:
//    void addPendingContent();

signals:
    void contentUnlocked();

private:
//    bool m_contentLocked;
    /// Key is packet serial number, value is a ContentChunk
    /// @note Would probably be better if we just used a preallocated array/QList here instead of the QMap?
    QMap<quint16, ContentChunk*> m_contentData;
    /// Used to store new content temporarily when the m_contentData is locked
    QList<QMap<quint16, ContentChunk*> > m_tempNewContent;

    quint16 m_currentSerNum;
};

#endif // CONTENTLIST_H
