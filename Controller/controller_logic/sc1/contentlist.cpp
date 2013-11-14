#include "contentlist.h"

ContentList::ContentList(QObject *parent) :
    QObject(parent)
{
//    m_latestRevNum = 0;
}

ContentList::ContentList(QVariantMap map)
{
//    if(map.contains("LatestRevNum"))
//    {
//        m_latestRevNum = map.value("LatestRevNum").toUInt();
//    }
//    else
//    {
//        m_latestRevNum = 0;
//    }

    if(map.contains("ContentPackets"))
    {
        foreach (QVariant var, map.value("ContentPackets").toList())
        {
            ContentPacket *packet = new ContentPacket(var.toMap());
            m_contentPackets.insert(packet->packetRevisionNumber(), packet);
        }
    }
}


bool ContentList::addContent(QMap<quint16, ContentPacket*> &newContentPackets)
{
    if(newContentPackets.isEmpty())
    {
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ContentList::addContent called with empty content Packets list, newContentAdded signal not emitted";
        return false;
    }

    /// Check if the maps contain content with the same serial number. If they do, remove the duplicates from m_contentData.
    QList<quint16> currentKeys = m_contentPackets.keys();
    QList<quint16> newKeys     = newContentPackets.keys();

    /// If the m_contentPackets is empty there is no need to go through these foreach-loops
    if(!currentKeys.isEmpty())
    {
        foreach (quint16 revNum, newKeys)
        {
            if(currentKeys.contains(revNum))
            {
                delete m_contentPackets.take(revNum);
            }
        }
    }
    /// Insert the new content(s) into m_contentList
    m_contentPackets.unite(newContentPackets);

    /// Emit newContentAdded if needed
    if(currentKeys.isEmpty() || currentKeys.last() < newKeys.last())
    {
//        m_latestRevNum = newKeys.last();
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ContentList::newContentAdded signal emitted";
        emit newContentAdded();
        return true;
    }
    else
    {
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ContentList::addContent called with old content, newContentAdded signal not emitted";
        return false;
    }
}

//void ContentList::addContent(QVariant contentData)
//{
//    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. ContentList::addContent(QVariant contentData) not implemented yet! Use ContentList::addContent(QMap<quint16, ContentUploadAction*> &contentData) instead";
//}

QList<ContentPacket> ContentList::getPackets(quint16 fromRevNo, int count, bool *skip)
{
    QList<ContentPacket> tempList;

    /// Iterator that points to the next content from the given minSerialNo
//    QMap<quint16, ContentPacket*>::Iterator ite = m_contentPackets.upperBound(fromRevNo);
    QMap<quint16, ContentPacket*>::Iterator ite = m_contentPackets.lowerBound(fromRevNo);

    /// Check if the iterator actually points to a proper value
    if(ite == m_contentPackets.end())
    {
        /// WAT DO? :(
//        qFatal("Error, failed to get requested Packets from the ContentList");
        //qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. failed to get requested Packets from the ContentList";
    }
    else
    {
        int nextSerialNo = ite.key();
        /// Check if there was a content packet with the given revision number or do we have to skip over
        if(fromRevNo != nextSerialNo) *skip = true;
        else                          *skip = false;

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

//UploadContentAction *ContentList::getAction(quint16 fromRevNo, int count, bool *skip)
//{
//    QList<ContentPacket> tempList = this->getPackets(fromRevNo, count, skip);

//    if(tempList.isEmpty()) return NULL;
//    else return new UploadContentAction(tempList);
//}


void ContentList::deleteObsoleteContent(QList<quint16> activeRevisions)
{
    if(m_contentPackets.isEmpty()) return;
    QList<quint16> currentRevisions = m_contentPackets.keys();

    foreach(quint16 rev, currentRevisions)
    {
        /// Check if the revision number is in the list of active revisions. If not delete the content from m_contentPackets
        if(!activeRevisions.contains(rev))
        {
            delete m_contentPackets.take(rev);
        }
    }
//    /// Update m_latestRevNum if packets were removed from the end
//    if(m_latestRevNum > currentRevisions.last())
//    {
//        m_latestRevNum = currentRevisions.last();
//    }
}

//quint16 ContentList::nextPacketRevision(quint16 revnum) const
//{
//    /// Iterator that points to the next content from the given revnum
//    QMap<quint16, ContentPacket*>::const_iterator ite = m_contentPackets.upperBound(revnum);
//    /// Check if the iterator actually points to a proper value
//    if(ite == m_contentPackets.end())
//    {
//        /// The given revision number was the highest one
//        return revnum;
//    }
//    else
//    {
//        return ite.key();
//    }
//}

void ContentList::clear()
{
//    m_latestRevNum = 0;
    foreach(ContentPacket *packet, m_contentPackets)
    {
        delete packet;
    }
    m_contentPackets.clear();
}

QVariantMap ContentList::toMap() const
{
    QVariantMap map;
//    map.insert("LatestRevNum", m_latestRevNum);
    QVariantList content;
    foreach(ContentPacket *packet, m_contentPackets)
    {
        content.append(packet->toMap());
    }
    map.insert("ContentPackets", content);

    return map;
}
