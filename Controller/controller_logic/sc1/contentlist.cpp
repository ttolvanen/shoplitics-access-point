#include "contentlist.h"

ContentList::ContentList(QObject *parent) :
    QObject(parent)
{
    m_latestRevNum = 0;
}



void ContentList::addContent(QMap<quint16, ContentPacket*> &contentData)
{
    if(contentData.isEmpty()) return;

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

        /// Finally insert the new content(s) into m_contentList
        m_contentData.unite(contentData);
        emit newContentAdded();

}

void ContentList::addContent(QVariant contentData)
{
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. ContentList::addContent(QVariant contentData) not implemented yet! Use ContentList::addContent(QMap<quint16, ContentUploadAction*> &contentData) instead";
}

QList<ContentPacket> ContentList::getPackets(quint16 minRevNo, int count, bool *skip)
{
    QList<ContentPacket> tempList;

    /// Iterator that points to the next content from the given minSerialNo
    QMap<quint16, ContentPacket*>::Iterator ite = m_contentData.upperBound(minRevNo);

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
        if(minRevNo + 1 != nextSerialNo) *skip = true;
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
    return tempList;
}

UploadContentAction *ContentList::getAction(quint16 minSerialNo, int count, bool *skip)
{
    QList<ContentPacket> tempList = this->getPackets(minSerialNo, count, skip);

    if(tempList.isEmpty()) return NULL;
    else return new UploadContentAction(tempList);
}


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
