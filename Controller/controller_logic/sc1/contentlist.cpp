#include "contentlist.h"

ContentList::ContentList(QObject *parent) :
    QObject(parent)
{
//    m_contentLocked = false;
    m_latestRevNum = 0;
//    m_currentSerNum = 0;
//    m_newContentReceived = false;
}



void ContentList::addContent(QMap<quint16, ContentPacket*> &contentData)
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
            /// @note This is commented because the backend now tells us which revision numbers are active and we delete obsolete content according to that in ContentList::deleteObsoleteContent method
//            foreach (ContentChunk* newChunk, contentData)
//            {
//                foreach (ContentChunk* oldChunk, m_contentData)
//                {
//                    if(newChunk->contentType()   == oldChunk->contentType() &&
//                       newChunk->contentNumber() == oldChunk->contentNumber())
//                    {
//                        delete m_contentData.take(oldChunk->packetSerialNumber());
//                    }
//                }
//            }
        }
        /// Store the "highest" serial number
        m_latestRevNum = newKeys.last();

        /// Update m_newContentReceived
//        if(m_currentSerNum != m_latestSerNum) m_newContentReceived = true;

        /// Finally insert the new content(s) into m_contentList
        m_contentData.unite(contentData);
        emit newContentAdded();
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

QList<ContentPacket> ContentList::getPackets(quint16 minSerialNo, int count, bool *skip)
{
    QList<ContentPacket> tempList;

//    /// Should never be locked(?)
//    if(!m_contentLocked)
//    {
//        m_contentLocked = true;

        /// Iterator that points to the next content from the given minSerialNo
        QMap<quint16, ContentPacket*>::Iterator ite = m_contentData.upperBound(minSerialNo);

        /// Check if the iterator actually points to a proper value
        if(ite == m_contentData.end())
        {
            /// WAT DO? :(
            qFatal("Error, failed to get requested Packets from the ContentList");
        }
        else
        {
            int nextSerialNo = ite.key();
            /// Check if the next content's revision number is "consecutive"
            if(minSerialNo + 1 != nextSerialNo) *skip = true;
            else                                *skip = false;

            for(int i = 0; i < count; i++)
            {
                /// Make a copy of the Content Action
                tempList.append(ContentPacket(*ite.value()));
                ite++;
                /// @todo CHECK FOR SERIAL NUMBER INTEGER OVERFLOW!!!
                /// Check if we jumped over any serial numbers
                if(++nextSerialNo != ite.key())
                {
                    /// The next content doesn't have a consecutive serial number, don't add any more Content Actions in the list
                    break;
                }
            }
        }
//    }

        return tempList;
}

UploadContentAction *ContentList::getAction(quint16 minSerialNo, int count, bool *skip)
{
    QList<ContentPacket> tempList = this->getPackets(minSerialNo, count, skip);

    if(tempList.isEmpty()) return NULL;
    else return new UploadContentAction(tempList);
}

//void ContentList::unlockContent()
//{
//    m_contentLocked = false;
    //    emit contentUnlocked();
//}

void ContentList::deleteObsoleteContent(QList<quint16> activeRevisions)
{
    QList<quint16> currentRevisions = m_contentData.keys();

    foreach(quint16 rev, currentRevisions)
    {
        /// Check if the revision number is in the list of active revisions. If not delete the content from m_contentData
        if(!activeRevisions.contains(rev))
        {
            delete m_contentData.take(rev);
        }
    }
}

quint16 ContentList::nextPacketRevision(quint16 revnum) const
{
    /// Iterator that points to the next content from the given revnum
    QMap<quint16, ContentPacket*>::const_iterator ite = m_contentData.upperBound(revnum);
    /// Check if the iterator actually points to a proper value
    if(ite == m_contentData.end())
    {
        /// The given revision number was the highest one
        return revnum;
    }
    else
    {
        return ite.key();
    }
}
