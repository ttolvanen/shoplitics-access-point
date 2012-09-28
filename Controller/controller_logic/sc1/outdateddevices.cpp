#include "outdateddevices.h"

OutdatedDevices::OutdatedDevices()
{
}

QList<QString> OutdatedDevices::getVIDsOfTagsWithLowerRevision(quint16 revnum) const
{
    QList<QString> temp;
    for(int i = 0; i < m_outDatedDevices.count(); i++)
    {
        if(m_outDatedDevices.at(i).second < revnum)
        {
            temp.append(m_outDatedDevices.at(i).first);
        }
    }
    return temp;
}

void OutdatedDevices::insertTag(QString vid, quint16 revnum)
{
    m_outDatedDevices.append(QPair<QString,quint16>(vid, revnum));
}

void OutdatedDevices::clear()
{
    m_outDatedDevices.clear();
}

int OutdatedDevices::getLowestRevision() const
{
    int temp = 0xFFFFF;
    for(int i = 0; i < m_outDatedDevices.count(); i++)
    {
        if((int)m_outDatedDevices.at(i).second < temp) temp = m_outDatedDevices.at(i).second;
    }
    /// Check if the list was empty
    if(temp == 0xFFFFF) return -1;
    else                return temp;
}
