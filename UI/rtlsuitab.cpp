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

    m_orderBeaconsByVid = true;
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
}

void RtlsUiTab::drawData()
{
    if(!m_selected) return;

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
        while(iter != m_beaconList.constEnd())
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
        while(iter != rssiMap.constEnd())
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

    emit drawFrame();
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
