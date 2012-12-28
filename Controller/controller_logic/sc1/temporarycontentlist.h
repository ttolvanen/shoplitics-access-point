#ifndef TEMPORARYCONTENTLIST_H
#define TEMPORARYCONTENTLIST_H

#include <QList>
#include <QPair>
#include "actions/contentactions.h"

class TemporaryContentList
{
public:
    TemporaryContentList();

    void pushNewContent(QPair<QList<quint16>, QMap<quint16, ContentPacket*> > &contentPair);
    QPair<QList<quint16>, QMap<quint16, ContentPacket*> > popNewContent();

private:
    QList<
        QPair<
            QList<quint16>,
            QMap <quint16, ContentPacket*>
        >
    > m_tempContentList;
};

#endif // TEMPORARYCONTENTLIST_H
