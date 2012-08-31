#include "contentlist.h"

ContentList::ContentList(QObject *parent) :
    QObject(parent)
{
//    m_contentLocked = false;
    m_currentSerNum = 0;
}



void ContentList::addContent(QMap<quint16, ContentChunk*> &contentData)
{
    if(contentData.isEmpty()) return;

//    if(m_contentLocked)
//    {
//        m_tempNewContent.append(contentData);
//    }
//    else
//    {
//        /// Lock content (unnecessary in non-multithreaded environment, and even then a mutex should be used instead)
//        m_contentLocked = true;

        /// Check if the maps contain content with the same serial number. If they do, remove the duplicates from m_contentData.
        QList<quint16> currentKeys = m_contentData.keys();
        QList<quint16> newKeys     =   contentData.keys();
        /// If the m_contentData is empty there is no need to go through these foreach-loops
        if(!currentKeys.isEmpty())
        {
            foreach (quint16 sNum, newKeys)
            {
                if(currentKeys.contains(sNum))
                {
                    delete m_contentData.take(sNum);
                }
            }

            /// Remove old content from m_contentData that is replaced by the new stuff
            foreach (ContentChunk* newChunk, contentData)
            {
                foreach (ContentChunk* oldChunk, m_contentData)
                {
                    if(newChunk->contentType()   == oldChunk->contentType() &&
                       newChunk->contentNumber() == oldChunk->contentNumber())
                    {
                        delete m_contentData.take(oldChunk->packetSerialNumber());
                    }
                }
            }
        }
        /// Store the "highest" serial number
        m_currentSerNum = newKeys.last();

        /// Finally insert the new content(s) into m_contentList
        m_contentData.unite(contentData);
//        /// Unlock content
//        m_contentLocked = false;
//        emit contentUnlocked();
//    }
}

void ContentList::addContent(QVariant contentData)
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. ContentList::addContent(QVariant contentData) not implemented yet! Use ContentList::addContent(QMap<quint16, ContentUploadAction*> &contentData) instead";
}

//void ContentList::addPendingContent()
//{
//    if(!m_tempNewContent.isEmpty())
//    {
//        /// Lock content (unnecessary in non-multithreaded environment, and even then a mutex should be used instead)
//        m_contentLocked = true;

//        /// Combine all pending maps into one and remove duplicate entries at the same time
//        QMap<quint16, ContentUploadAction*> contentData = m_tempNewContent.takeAt(0);

//        while(m_tempNewContent.count())
//        {
//            /// Check if the maps contain content with the same serial number. If they do remove the duplicates.
//            QList<quint16> keys1 = contentData.keys();
//            QList<quint16> keys2 = m_tempNewContent.at(0).keys();
//            foreach (quint16 sNum, keys2)
//            {
//                if(keys1.contains(sNum))
//                {
//                    delete contentData.take(sNum);
//                }
//            }

//            /// Remove old content
//            foreach (ContentUploadAction* action1, m_tempNewContent.at(0))
//            {
//                foreach (ContentUploadAction* action2, contentData)
//                {
//                    if(action1->contentType()   == action2->contentType() &&
//                       action1->contentNumber() == action2->contentNumber())
//                    {
//                        delete contentData.take(action2->serialNumber());
//                    }
//                }
//            }

//            contentData.unite(m_tempNewContent.takeAt(0));
//        }

//        /// Unlock content
//        m_contentLocked = false;
//        /// Call addContent with the created map
//        addContent(contentData);
//        /// We don't need to emit the contentUnlocked signal again (?)
//    }
//}

QList<ContentChunk> ContentList::getChunks(quint16 minSerialNo, int count)
{
    QList<ContentChunk> tempList;

//    /// Should never be locked(?)
//    if(!m_contentLocked)
//    {
//        m_contentLocked = true;

        /// Iterator that points to the next content from the given minSerialNo
        QMap<quint16, ContentChunk*>::Iterator ite = m_contentData.upperBound(minSerialNo);

        /// Check if the iterator actually points to a proper value
        if(ite == m_contentData.end())
        {
            /// WAT DO? :(
        }
        else
        {
            int previousSerialNo = ite.key();

            for(int i = 0; i < count; i++)
            {
                /// Make a copy of the Content Action
                tempList.append(ContentChunk(*ite.value()));
                ite++;
                /// @todo CHECK FOR SERIAL NUMBER INTEGER OVERFLOW!!!
                /// Check if we jumped over any serial numbers
                if(++previousSerialNo != ite.key())
                {
                    /// The next content doesn't have a consecutive serial number, don't add any more Content Actions in the list
                    break;
                }
            }
        }
//    }

        return tempList;
}

UploadContentAction *ContentList::getAction(quint16 minSerialNo, int count)
{
    QList<ContentChunk> tempList = this->getChunks(minSerialNo, count);

    if(tempList.isEmpty()) return NULL;
    else return new UploadContentAction(tempList);
}

void ContentList::unlockContent()
{
//    m_contentLocked = false;
//    emit contentUnlocked();
}
