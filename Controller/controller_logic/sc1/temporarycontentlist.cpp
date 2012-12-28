#include "temporarycontentlist.h"

TemporaryContentList::TemporaryContentList()
{
}

void TemporaryContentList::pushNewContent(QPair<QList<quint16>, QMap<quint16, ContentPacket *> > &contentPair)
{
    m_tempContentList.append(contentPair);
}

QPair<QList<quint16>, QMap<quint16, ContentPacket *> > TemporaryContentList::popNewContent()
{
    return m_tempContentList.takeFirst();
}
