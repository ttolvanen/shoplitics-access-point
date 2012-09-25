#include "outdateddevices.h"

OutdatedDevices::OutdatedDevices()
{
}

QList<QString> OutdatedDevices::getVIDsOfTagsWithLowerRevision(quint16 revnum)
{
    QList<QString> temp;
    foreach (QPair<QString,revnum> dataPair, m_outDatedDevices)
    {
        if(dataPair.second < revnum)
        {
            temp.append(dataPair.first);
        }
    }
    return temp;
}

void OutdatedDevices::insertTag(QString vid, quint16 revnum)
{
    m_outDatedDevices.append(QPair(vid, revnum));
}

void OutdatedDevices::clear()
{
    m_outDatedDevices.clear();
}

int OutdatedDevices::getLowestRevision() const
{
    int temp = 0xFFFFF;
    foreach (QPair<QString,revnum> dataPair, m_outDatedDevices)
    {
        if((int)dataPair.second < temp) temp = dataPair.second;
    }
    /// Check if the list was empty
    if(temp == 0xFFFFF) return -1;
    else                return temp;
}
