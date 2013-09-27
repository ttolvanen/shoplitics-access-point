#ifndef RTLSUITAB_H
#define RTLSUITAB_H

#include <QtAlgorithms>
#include "uitab.h"
#include "ui.h"
#include "beacon.h"

class RtlsUiTab : public UiTab
{
Q_OBJECT
public:
    RtlsUiTab();

private slots:
    //void rtlsStatus(int lastCycleHeardBeacons, int lastCycleHeardTagsAverage, int lastCycleHeardTagsMax, QMap<QString, int> &beaconRSSIList);
    void rtlsStatus(QList<Beacon*> &heardBeacons, int apHeardTagCount);
    void drawData();
public slots:
    void drawBackground();
    bool input(int key);

private:
    QQueue<int> m_heardBeaconsList;
    QQueue<int> m_heardTagsListAverage;
    QQueue<int> m_heardTagsListMax;

    QMap<QString, Beacon*> m_beaconList;
    //QMap<QString, int>  m_beaconRssiList;
    //QMap<QString, bool> m_beaconStateOutdated;  ///< Used to indicate if the Beacon RSSI value in the above list is outdated or not

    bool m_orderBeaconsByVid;
    /// screen coordinates for data
    QPoint m_heardBeaconsCoord;
    QPoint m_heardTagsCoord;
    QPoint m_beaconRssiCoord;
};

#endif // RTLSUITAB_H
