#include "contentlist.h"

ContentList::ContentList(QObject *parent) :
    QObject(parent)
{
}



void ContentList::addContent(QMap<quint16, ContentUploadAction*> &contentData)
{
    if(m_contentLocked)
    {
        m_tempNewContent.append(contentData);
    }
    else
    {
        /// Lock content (unnecessary in non-multithreaded environment, and even then a mutex should be used instead)
        m_contentLocked = true;

        /// Check if the maps contain content with the same serial number. If they do remove the duplicates from m_contentData.
        QList<quint16> currentKeys = m_contentData.keys();
        QList<quint16> newKeys     =   contentData.keys();
        foreach (quint16 sNum, newKeys)
        {
            if(currentKeys.contains(sNum))
            {
                delete m_contentData.take(sNum);
            }
        }

        /// Remove old content from m_contentList that is replaced by the new stuff
        foreach (ContentUploadAction* newAction, contentData)
        {
            foreach (ContentUploadAction* oldAction, m_contentData)
            {
                if(newAction->contentType()   == oldAction->contentType() &&
                   newAction->contentNumber() == oldAction->contentNumber())
                {
                    delete m_contentData.take(oldAction->serialNumber());
                }
            }
        }

        /// Finally insert the new content(s) into m_contentList
        m_contentData.unite(contentData);
        /// Unlock content
        m_contentLocked = false;
        emit contentUnlocked();
    }
}

void ContentList::addContent(QVariant contentData)
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. ContentList::addContent(QVariant contentData) not implemented yet! Use ContentList::addContent(QMap<quint16, ContentUploadAction*> &contentData) instead";
}

void ContentList::addPendingContent()
{
    if(!m_tempNewContent.isEmpty())
    {
        /// Lock content (unnecessary in non-multithreaded environment, and even then a mutex should be used instead)
        m_contentLocked = true;

        /// Combine all pending maps into one and remove duplicate entries at the same time
        QMap<quint16, ContentUploadAction*> contentData = m_tempNewContent.takeAt(0);

//        for(int i = 0; i < m_tempNewContent.count(); i++)
        while(m_tempNewContent.count())
        {
            /// Check if the maps contain content with the same serial number. If they do remove the duplicates.
            QList<quint16> keys1 = contentData.keys();
            QList<quint16> keys2 = m_tempNewContent.at(0).keys();
            foreach (quint16 sNum, keys2)
            {
                if(keys1.contains(sNum))
                {
                    delete contentData.take(sNum);
                }
            }

            /// Remove old content
            foreach (ContentUploadAction* action1, m_tempNewContent.at(0))
            {
                foreach (ContentUploadAction* action2, contentData)
                {
                    if(action1->contentType()   == action2->contentType() &&
                       action1->contentNumber() == action2->contentNumber())
                    {
                        delete contentData.take(action2->serialNumber());
                    }
                }
            }

            contentData.unite(m_tempNewContent.takeAt(0));
        }

        /// Unlock content
        m_contentLocked = false;
        /// Call addContent with the created map
        addContent(contentData);
        /// We don't need to emit the contentUnlocked signal again (?)
    }
}

QList<ContentUploadAction*> ContentList::getActions(quint16 minSerialNo, int count)
{
    QList<ContentUploadAction*> tempList;

    /// Should never be locked(?)
    if(!m_contentLocked)
    {
        m_contentLocked = true;

        QMap<quint16, ContentUploadAction*>::Iterator ite = m_contentData.upperBound(minSerialNo - 1);

        for(int i = 0; i < count; i++)
        {
            tempList.append(new ContentUploadAction(*ite.value()));
            ite++;
        }
    }

    return tempList;
}

void ContentList::unlockContent()
{
    m_contentLocked = false;
    emit contentUnlocked();
}
