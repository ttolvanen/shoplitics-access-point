#ifndef OUTDATEDDEVICES_H
#define OUTDATEDDEVICES_H

#include <QList>
#include <QPair>

class OutdatedDevices
{
public:
    OutdatedDevices();

    QList<QString> getVIDsOfTagsWithLowerRevision(quint16 revnum) const;

    void insertTag(QString vid, quint16 revnum);

    void clear();

    int getLowestRevision() const;

private:
    QList<QPair<QString, quint16> > m_outDatedDevices;
};

#endif // OUTDATEDDEVICES_H
