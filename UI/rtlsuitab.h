#ifndef RTLSUITAB_H
#define RTLSUITAB_H

#include <QtAlgorithms>
#include <QtEndian>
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
    void vpnStatus(const QString &vpnServerAddress, bool vpnConnected, const QString &vpnIp);
    void gatewayParams(const QByteArray &gatewayParams);

    void drawData();
    void drawRtlsData();
    void drawParameters();
    void drawVpnStatus();
public slots:
    void drawBackground();
    bool input(int key);

private:
    QQueue<int> m_heardBeaconsList;
    QQueue<int> m_heardTagsListAverage;
    QQueue<int> m_heardTagsListMax;

    QMap<QString, Beacon*> m_beaconList;

    bool m_orderBeaconsByVid;
    /// screen coordinates for data
    QPoint m_heardBeaconsCoord;
    QPoint m_heardTagsCoord;
    QPoint m_beaconRssiCoord;
    QPoint m_paramCoord;
    QPoint m_vpnCoord;

    /// Rtls gateway parameters that are populated in the gatewayParams slot
    int m_dataChannel;
    int m_txPower;
    int m_floodTime;
    int m_txPeriod;
    bool m_leaveSync;
    bool m_beaconIrTx;
    bool m_beaconRandomSync;
    int m_mode;
    int m_randomSyncTime;
    int m_locationTxPower;
    int m_ph1TxTime;
    int m_ph1Channel;
    int m_ph2TxTime;
    int m_ph2Channel;
    int m_ph2TxParams;

    QString m_vpnIp;
    QString m_vpnServerAddress;
    bool    m_vpnConnected;
};

#endif // RTLSUITAB_H
