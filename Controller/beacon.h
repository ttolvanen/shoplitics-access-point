#ifndef BEACON_H
#define BEACON_H

#include "controller_conf.h"
#include <QString>

class Beacon /*: public QObject*/
{
    //Q_OBJECT
public:
    Beacon(const QString &vid, int b2ApRssi, int tagsHeard)
    {
        m_vid = vid;
        m_b2ApRssi = b2ApRssi;
        m_tagsHeard = tagsHeard;
        m_outdated = false;
    }

    QString vid() const
    {
        return m_vid;
    }

    int beacon2ApRssi() const
    {
        return m_b2ApRssi;
    }

    void updateBeacon2ApRssi(const int rssi)
    {
        m_b2ApRssi = rssi;
    }

    int tagsHeard() const
    {
        return m_tagsHeard;
    }

    void updateTagsHeard(const int tagCount)
    {
        m_tagsHeard = tagCount;
    }

    bool isOutdated() const
    {
        return m_outdated;
    }

    void setOutdated()
    {
        m_outdated = true;
    }

    void beaconDetected()
    {
        m_outdated = false;
    }

private:
    QString m_vid;
    int m_b2ApRssi;
    int m_tagsHeard;
    //QTime m_lastSeen;
    bool m_outdated;
};
#endif //BEACON_H
