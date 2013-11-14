#include "rtlsuitab.h"
#if defined(Q_WS_QWS)
#include <curses.h>
#else
#include <ncursesw/ncurses.h>
#endif

RtlsUiTab::RtlsUiTab() : UiTab("Rtls")
{
    m_heardBeaconsCoord.setX(2);
    m_heardBeaconsCoord.setY(2);

    m_heardTagsCoord.setX(2);
    m_heardTagsCoord.setY(14);

    m_beaconRssiCoord.setX(50);
    m_beaconRssiCoord.setY(2);

    m_paramCoord.setX(2);
    m_paramCoord.setY(30);

    m_vpnCoord.setX(50);
    m_vpnCoord.setY(43);

    m_orderBeaconsByVid = true;

    m_dataChannel = -1;
    m_txPower = -1;
    m_floodTime = -1;
    m_txPeriod = -1;
    m_leaveSync = false;
    m_beaconIrTx = false;
    m_beaconRandomSync = false;
    m_mode = -1;
    m_randomSyncTime = -1;
    m_locationTxPower = -1;
    m_ph1TxTime = -1;
    m_ph1Channel = -1;
    m_ph2TxTime = -1;
    m_ph2Channel = -1;
    m_ph2TxParams = -1;

    m_vpnServerAddress = "Uninitialized";
    m_vpnConnected = false;
}

void RtlsUiTab::rtlsStatus(QList<Beacon*> &heardBeacons, int apHeardTagCount)
{
    m_heardBeaconsList.enqueue(heardBeacons.size());
    if(m_heardBeaconsList.size() > 10) m_heardBeaconsList.dequeue();

    /// Count the average amount of tags heard last cycle & get the maximum amount of tags heard too also
    int i;
    int maxTagsHeard = apHeardTagCount;
    int averageTagsHeard = apHeardTagCount;
    int divisor = heardBeacons.size() + 1;  ///< Because the list size might change in the for loop we have to store the divisor used in the average calculation here

    for(i = 0; i < heardBeacons.size(); i++)
    {
        if(heardBeacons.at(i)->tagsHeard() > maxTagsHeard) maxTagsHeard = heardBeacons.at(i)->tagsHeard();

        averageTagsHeard += heardBeacons.at(i)->tagsHeard();

        /// Update the beacon status 
        if(m_beaconList.contains(heardBeacons.at(i)->vid()))
        {
            m_beaconList.value(heardBeacons.at(i)->vid())->beaconDetected();
            m_beaconList.value(heardBeacons.at(i)->vid())->updateBeacon2ApRssi(heardBeacons.at(i)->beacon2ApRssi());
            m_beaconList.value(heardBeacons.at(i)->vid())->updateTagsHeard(heardBeacons.at(i)->tagsHeard());
        }
        else    /// add the new beacon to the map
        {
            Beacon *b = heardBeacons.takeAt(i);
            m_beaconList.insert(b->vid(), b);
            i--;    ///< Decrement the index because we removed an item from the list
        }
    }

    averageTagsHeard = averageTagsHeard / divisor;

    m_heardTagsListAverage.enqueue(averageTagsHeard);
    if(m_heardTagsListAverage.size() > 10) m_heardTagsListAverage.dequeue();

    m_heardTagsListMax.enqueue(maxTagsHeard);
    if(m_heardTagsListMax.size() > 10) m_heardTagsListMax.dequeue();

    drawBackground();
    drawData();
}

void RtlsUiTab::vpnStatus(const QString &vpnServerAddress, bool vpnConnected, const QString &vpnIp)
{
    m_vpnServerAddress = vpnServerAddress;
    m_vpnConnected = vpnConnected;
    m_vpnIp = vpnIp;

    drawBackground();
    drawData();
}

void RtlsUiTab::gatewayParams(const QByteArray &gatewayParams)
{
    /// Check file length
    if(gatewayParams.size() == 16)
    {
        m_dataChannel = gatewayParams.at(0);
        m_txPower = gatewayParams.at(1);
        m_floodTime = (((quint8)gatewayParams.at(4)) >> 2) * 10;
        m_txPeriod = (qFromBigEndian<quint16>((uchar*)gatewayParams.mid(4,2).data()) & 0x03FF) * 100;
        m_leaveSync = (quint8)gatewayParams.at(6) & 0x40;
        m_beaconIrTx = (quint8)gatewayParams.at(6) & 0x20;
        m_beaconRandomSync = (quint8)gatewayParams.at(6) & 0x10;
        m_mode = (quint8)gatewayParams.at(6) & 0x07;
        m_randomSyncTime = gatewayParams.at(7);
        m_locationTxPower = gatewayParams.at(8);
        m_ph1TxTime = qFromBigEndian<quint16>((uchar*)gatewayParams.mid(9,2).data());
        m_ph1Channel = gatewayParams.at(11);
        m_ph2TxTime = qFromBigEndian<quint16>((uchar*)gatewayParams.mid(12,2).data());
        m_ph2Channel = gatewayParams.at(14);
        m_ph2TxParams = gatewayParams.at(15);
    }
    else
    {
        m_dataChannel = -1;
        m_txPower = -1;
        m_floodTime = -1;
        m_txPeriod = -1;
        m_leaveSync = false;
        m_beaconIrTx = false;
        m_beaconRandomSync = false;
        m_mode = -1;
        m_randomSyncTime = -1;
        m_locationTxPower = -1;
        m_ph1TxTime = -1;
        m_ph1Channel = -1;
        m_ph2TxTime = -1;
        m_ph2Channel = -1;
    }
    drawBackground();
    drawData();
}

void RtlsUiTab::drawBackground()
{
    if(!m_selected) return;
    /// Clear old data from screen
    clear();
    /// Print the headers
    attron(A_UNDERLINE);
    move(m_heardBeaconsCoord.y(), m_heardBeaconsCoord.x());
    addstr("Beacon count");

    move(m_heardTagsCoord.y(), m_heardTagsCoord.x());
    addstr("Average & max tag counts");

    move(m_beaconRssiCoord.y(), m_beaconRssiCoord.x());
    addstr("Beacon RSSI values and tag count");
    attroff(A_UNDERLINE);
    /// Print out the Beacon ordering mode
    if(m_orderBeaconsByVid)
    {
        addstr(" (");
        attron(A_UNDERLINE);
        addch('O');
        attroff(A_UNDERLINE);
        addstr("rdered by VID)");
    }
    else
    {
        addstr(" (");
        attron(A_UNDERLINE);
        addch('O');
        attroff(A_UNDERLINE);
        addstr("rdered by RSSI)");
    }

    addstr(" (");
    attron(A_UNDERLINE);
    addch('C');
    attroff(A_UNDERLINE);
    addstr("lear list)");

    move(m_paramCoord.y(), m_paramCoord.x());
    attron(A_UNDERLINE);
    addstr("Gateway Parameters (0xD0)");
    attroff(A_UNDERLINE);
}

void RtlsUiTab::drawData()
{
    if(m_selected)
    {
        drawRtlsData();
        drawParameters();
        drawVpnStatus();
    }
    emit drawFrame();
}

void RtlsUiTab::drawRtlsData()
{
    move(m_heardBeaconsCoord.y(), m_heardBeaconsCoord.x());
    for(int i = m_heardBeaconsList.size() - 1; i >= 0; i--)
//    for(int i = 0; i < m_heardBeaconsList.size(); i++)
    {
        move(getcury(stdscr)+1, m_heardBeaconsCoord.x());
        addstr(QByteArray::number(m_heardBeaconsList.at(i)).data());
    }

    move(m_heardTagsCoord.y(), m_heardTagsCoord.x());
    for(int i = m_heardTagsListAverage.size() - 1; i >= 0; i--)
//    for(int i = 0; i < m_heardTagsListAverage.size(); i++)
    {
        move(getcury(stdscr)+1, m_heardTagsCoord.x());
        addstr(QByteArray::number(m_heardTagsListAverage.at(i)).data());
    }

    move(m_heardTagsCoord.y(), m_heardTagsCoord.x() + 10);
    for(int i = (m_heardTagsListMax.size() - 1); i >= 0; i--)
//    for(int i = 0; i < m_heardTagsListMax.size(); i++)
    {
        move(getcury(stdscr)+1, m_heardTagsCoord.x() + 10);
        addstr(QByteArray::number(m_heardTagsListMax.at(i)).data());
    }

    move(m_beaconRssiCoord.y() + 2, m_beaconRssiCoord.x());

    if(m_orderBeaconsByVid)
    {
        QMap<QString, Beacon*>::const_iterator iter = m_beaconList.constBegin();
        while(iter != m_beaconList.constEnd() && getcury(stdscr) < m_vpnCoord.y())
        {
            if(iter.value()->isOutdated())
            {
                addstr("* ");
            }
            else
            {
                addstr("  ");
            }
            UI::addQStr(iter.key());
            addstr(" : ");
            addstr(QByteArray::number(iter.value()->beacon2ApRssi()).data());
            addstr(", ");
            addstr(QByteArray::number(iter.value()->tagsHeard()).data());
            addstr(" tags");
            /// Set data as outdated
            iter.value()->setOutdated();
            iter++;
            move(getcury(stdscr) + 1, m_beaconRssiCoord.x());
        }
    }
    else
    {
        QMap<int, Beacon*> rssiMap;
        /// Populate the map
        foreach(Beacon *b, m_beaconList)
        {
            rssiMap.insert(b->beacon2ApRssi(), b);
        }
        /// Iterate forwards because we want the weakest RSSI values to the top
        QMap<int, Beacon*>::const_iterator iter = rssiMap.constBegin();
        //for(int i = 0; i < rssiMap.length(); i++)
        while(iter != rssiMap.constEnd() && getcury(stdscr) < m_vpnCoord.y())
        {
            if(iter.value()->isOutdated())
            {
                addstr("* ");
            }
            else
            {
                addstr("  ");
            }
            UI::addQStr(iter.value()->vid());
            addstr(" : ");
            addstr(QByteArray::number(iter.key()).data());
            addstr(", ");
            addstr(QByteArray::number(iter.value()->tagsHeard()).data());
            addstr(" tags");
            /// Set data as outdated
            iter.value()->setOutdated();
            iter++;
            move(getcury(stdscr) + 1, m_beaconRssiCoord.x());
        }
    }
}

void RtlsUiTab::drawParameters()
{
    /// Check if the parameters are valid
    if(m_dataChannel < 0)
    {
        /// Invalid/uninitialized parameters
        move(m_paramCoord.y()+1, m_paramCoord.x());
        addstr("Uninitialized!");
    }
    else
    {
        move(m_paramCoord.y()+1, m_paramCoord.x());
        addstr("Data Channel:              0x");
        addstr(QByteArray::number(m_dataChannel, 16).data());

        move(getcury(stdscr)+1, m_paramCoord.x());
        addstr("TX Power:                  ");
        addstr(QByteArray::number(m_txPower).data());
        addstr(" dBm");

        move(getcury(stdscr)+1, m_paramCoord.x());
        addstr("Flood Time:                ");
        addstr(QByteArray::number(m_floodTime).data());
        addstr(" ms");

        move(getcury(stdscr)+1, m_paramCoord.x());
        addstr("TX Period:                 ");
        addstr(QByteArray::number(m_txPeriod).data());
        addstr(" ms");

        move(getcury(stdscr)+1, m_paramCoord.x());
        addstr("Leave learned sync:        ");
        if(m_leaveSync) addstr("True");
        else            addstr("False");

        move(getcury(stdscr)+1, m_paramCoord.x());
        addstr("Beacon IR tx after sync:   ");
        if(m_beaconIrTx) addstr("True");
        else             addstr("False");

        move(getcury(stdscr)+1, m_paramCoord.x());
        addstr("Beacon random sync tx:     ");
        if(m_beaconRandomSync) addstr("True");
        else                   addstr("False");

        move(getcury(stdscr)+1, m_paramCoord.x());
        addstr("Mode:                      ");
        addstr(QByteArray::number(m_mode).data());

        move(getcury(stdscr)+1, m_paramCoord.x());
        addstr("Beacon random sync time:   ");
        addstr(QByteArray::number(m_randomSyncTime).data());

        move(getcury(stdscr)+1, m_paramCoord.x());
        addstr("Location message TX Power: ");
        addstr(QByteArray::number(m_locationTxPower).data());
        addstr(" dBm");

        move(getcury(stdscr)+1, m_paramCoord.x());
        addstr("Phase 1 TX time:           ");
        addstr(QByteArray::number(m_ph1TxTime).data());
        addstr(" ms");

        move(getcury(stdscr)+1, m_paramCoord.x());
        addstr("Phase 1 TX Channel:        0x");
        addstr(QByteArray::number(m_ph1Channel,16).data());

        move(getcury(stdscr)+1, m_paramCoord.x());
        addstr("Phase 2 TX Time:           ");
        addstr(QByteArray::number(m_ph2TxTime).data());
        addstr(" ms");

        move(getcury(stdscr)+1, m_paramCoord.x());
        addstr("Phase 2 TX Channel:        0x");
        addstr(QByteArray::number(m_ph2Channel,16).data());

        move(getcury(stdscr)+1, m_paramCoord.x());
        addstr("Phase 2 TX Slot length:    ");
        addstr(QByteArray::number(m_ph2TxParams & 0x0F).data());
    }
}

void RtlsUiTab::drawVpnStatus()
{
    move(m_vpnCoord.y(), m_vpnCoord.x());
    addstr("VPN Address:           ");
    UI::addQStr(m_vpnServerAddress);

    move(m_vpnCoord.y()+1, m_vpnCoord.x());
    addstr("VPN Connection status: ");
    if(!m_vpnConnected) addstr("Disconnected");
    else
    {
        addstr("Connected ");
        UI::addQStr(m_vpnIp);
    }
}

bool RtlsUiTab::input(int key)
{
    switch(key)
    {
        case 'o':          ///< Change the ordering of the Beacon RSSI list
        case 'O':
            m_orderBeaconsByVid = !m_orderBeaconsByVid;
            drawBackground();
            drawData();
            return true;

        case 'c':
        case 'C':
            qDeleteAll(m_beaconList);
            m_beaconList.clear();
            drawBackground();
            drawData();
        default:
            return false;
    }
}
