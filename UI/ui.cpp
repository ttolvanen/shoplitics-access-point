
#include "ui.h"
#include <ncurses.h>

void endCurses();

UI::UI()
{
    /**
     * This will put the console into curses mode.  If curses mode is being
     * entered for the first time, the screen will be cleared.  If it is
     * being re-entered after a call to endCurses(), then the previous
     * screen contents will be restored.
     */
    initscr();
    cbreak();
    noecho();
    intrflush(stdscr, false);
    keypad(stdscr, true);
    atexit(endCurses);  // Make sure endCurses() is called when program ends.
//    curses_started = true;

    selectedTab = 0;

    pendingRequestsX = 2;
    pendingRequestsY = 2;

    runningRequestsX = 2;
    runningRequestsY = 4;

    beaconsX = 2;
    beaconsY = 200;

    tagsX    = 200;
    tagsY    = 200;
}

UI::~UI()
{
    endCurses();
}


void UI::drawFrame(QByteArray header, int startrow, int startcol, int endrow, int endcol)
{
    int saverow, savecol;
    getyx(stdscr,saverow,savecol);
    mvaddch(startrow,startcol,ACS_ULCORNER);
    for (int i = startcol + 1; i < endcol; i++)
    {
        addch(ACS_HLINE);
    }
    addch(ACS_URCORNER);
    for (int i = startrow +1; i < endrow; i++) 
    {
        mvaddch(i,startcol,ACS_VLINE);
        mvaddch(i,endcol,ACS_VLINE);
    }
    mvaddch(endrow,startcol,ACS_LLCORNER);
    for (int i = startcol + 1; i < endcol; i++)
    {
        addch(ACS_HLINE);
    }
    addch(ACS_LRCORNER);
    /// Write header text to top middle of the frame
    /// First we check if any text was passed to the method
    if(!header.isEmpty())
    {
        /// Next we check if the text fits in the frame and set the textLength accordingly
        int frameWidth = endcol - startcol;
        int textLength;
        if(header.length() > (frameWidth - 2))
        {
            textLength = frameWidth - 2;
        }
        else
        {
            textLength = header.length();
        }
        move(startrow, textLength / 2);
        attron(A_BOLD);
        addnstr(header.data(), textLength);
        attroff(A_BOLD);
    }
    move(saverow,savecol);
    refresh();
}


void UI::backendStatus(int pendingRequestCount, int runningRequestCount, QList<RestRequest*> runningRequests)
{
    move(pendingRequestsY, pendingRequestsX);
    addstr("Pending REST requests: ");
    addstr(QByteArray::number(pendingRequestCount).data());

    move(runningRequestsY, runningRequestsX);
    addstr("Running REST requests: ");
    addstr(QByteArray::number(runningRequestCount).data());

    move(runningRequestsY + 2, runningRequestsX);
    for(int i = 0; i < runningRequests.size(); i++)
    {
        addstr(QByteArray::number(i + 1).data());
        addstr(": Request type ");
        addstr(runningRequests.at(i)->requestTypeToString().toAscii().data());
    }
}

void UI::rtlsCoreStatus(int beaconsHeardLastCycle, int tagsHeardLastCycleAverage)
{
    m_heardBeaconsList.enqueue(beaconsHeardLastCycle);
    if(m_heardBeaconsList.size() > 10) m_heardBeaconsList.dequeue();
    move(beaconsY, beaconsX);
    addstr("Amount of beacons heard in the previous cycles:");
    for(int i = 0; i < m_heardBeaconsList.size(); i++)
    {
        move(beaconsY+i+1, beaconsX + 2);
        addstr(QByteArray::number(m_heardBeaconsList.at(i)).data());
    }


    m_heardTagsList.enqueue(tagsHeardLastCycleAverage);
    if(m_heardTagsList.size() > 10) m_heardTagsList.dequeue();
    move(tagsY, tagsX);
    addstr("Average of the tags heard in the previous cycles:");
    for(int i = 0; i < m_heardTagsList.size(); i++)
    {
        move(tagsY+i+1, tagsX + 2);
        addstr(QByteArray::number(m_heardTagsList.at(i)).data());
    }
}

/**
 * This will exit curses mode and return the console to the usual
 * line-oriented input/output mode.  If it is called when curses
 * mode is not in effect, it will have no effect.
 */
void endCurses()
{
    if (/*curses_started &&*/ !isendwin()) endwin();
}


