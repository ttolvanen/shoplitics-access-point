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

void RtlsUiTab::rtlsStatus(int lastCycleHeardBeacons, int lastCycleHeardTagsAverage, QMap<QString, int> &beaconRSSIList)
{
    m_heardBeaconsList.enqueue(lastCycleHeardBeacons);
    if(m_heardBeaconsList.size() > 10) m_heardBeaconsList.dequeue();

    m_heardTagsList.enqueue(lastCycleHeardTagsAverage);
    if(m_heardTagsList.size() > 10) m_heardTagsList.dequeue();

    /// Iterate through the rssi list and replace the changed ones and mark as outdated the ones that haven't been heard in the last cycle
    QList<QString> newVids = beaconRSSIList.keys();
    QMap<QString, int>::iterator iter = m_beaconRssiList.begin();
    while(iter != m_beaconRssiList.end())
    {
        if(!newVids.contains(iter.key()))
        {
            /// This beacon was not heard on this cycle, mark the data as outdated
            m_beaconStateOutdated.insert(iter.key(), true);
        }
        else
        {
            /// Modify the rssi & data state
            m_beaconRssiList.insert(iter.key(), beaconRSSIList.value(iter.key()));
            m_beaconStateOutdated.insert(iter.key(), false);
            /// Remove added beacon from the new beacons list
            beaconRSSIList.remove(iter.key());
        }
        iter++;
    }
    /// Finally add the new beacons to the list
    iter = beaconRSSIList.begin();
    while(iter != beaconRSSIList.end())
    {
        /// Add the rssi & data state
        m_beaconRssiList.insert(iter.key(), iter.value());
        m_beaconStateOutdated.insert(iter.key(), false);
        iter++;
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
    addstr("Average tag count");

    move(m_beaconRssiCoord.y(), m_beaconRssiCoord.x());
    addstr("Beacon RSSI values");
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
}

void RtlsUiTab::drawData()
{
    if(!m_selected) return;

    move(m_heardBeaconsCoord.y(), m_heardBeaconsCoord.x());
    for(int i = 0; i < m_heardBeaconsList.size(); i++)
    {
        move(m_heardBeaconsCoord.y()+i+1, m_heardBeaconsCoord.x());
        addstr(QByteArray::number(m_heardBeaconsList.at(i)).data());
    }

    move(m_heardTagsCoord.y(), m_heardTagsCoord.x());
    for(int i = 0; i < m_heardTagsList.size(); i++)
    {
        move(m_heardTagsCoord.y()+i+1, m_heardTagsCoord.x());
        addstr(QByteArray::number(m_heardTagsList.at(i)).data());
    }

    move(m_beaconRssiCoord.y() + 2, m_beaconRssiCoord.x());

    if(m_orderBeaconsByVid)
    {
        QMap<QString, int>::const_iterator iter = m_beaconRssiList.constBegin();
        while(iter != m_beaconRssiList.constEnd())
        {
            addstr(iter.key().toAscii().data());
            addstr(" : ");
            addstr(QByteArray::number(iter.value()).data());
            if(m_beaconStateOutdated.value(iter.key()))
            {
                addstr(" *");
            }
            iter++;
            move(getcury(stdscr) + 1, m_beaconRssiCoord.x());
        }
    }
    else
    {
        QList<int> rssiList = m_beaconRssiList.values();
        /// Sort the list
        qSort(rssiList);
        /// Iterate forwards because we want the weakest RSSI values to the top
        for(int i = 0; i < rssiList.length(); i++)
        {
            /// We might have the same RSSI value in the list several times.
            /// In this case we just jump over it because the QMap gives all the corresponding keys at once anyway
            if(i < (rssiList.length() - 1) && rssiList.at(i) == rssiList.at(i+1))
            {
                continue;
            }
            QList<QString> vids = m_beaconRssiList.keys(rssiList.at(i));
            foreach(QString vid, vids)
            {
//                addstr(vid.toAscii().data());
                UI::addQStr(vid);
                addstr(" : ");
                addstr(QByteArray::number(rssiList.at(i)).data());
                if(m_beaconStateOutdated.value(vid))
                {
                    addstr(" *");
                }
                move(getcury(stdscr) + 1, m_beaconRssiCoord.x());
            }
        }
    }

    emit drawFrame();
}

bool RtlsUiTab::input(int key)
{
    switch(key)
    {
        case 'o':          ///< Change the ordering of the Beacon RSSI list
            m_orderBeaconsByVid = !m_orderBeaconsByVid;
            drawBackground();
            drawData();
            return true;
        default:
            return false;
    }
}
