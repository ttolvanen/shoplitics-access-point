#include "ui.h"

//#ifndef Q_OS_WIN32
//#include <sys/types.h>
//#include <sys/socket.h>
//#include <signal.h>
//#endif

#if defined(Q_WS_QWS)
#include <curses.h>
#else
#include <ncursesw/ncurses.h>
#endif

void endCurses();

//int UI::sigtermFd[] = {0};

UI::UI(const QByteArray &uid)
{
    m_inputThread = new QThread(this);
    m_input       = new UserInput();
    m_input->moveToThread(m_inputThread);
    QObject::connect(this, SIGNAL(startUserInput()), m_input, SLOT(inputLoop()), Qt::QueuedConnection);
    QObject::connect(m_input, SIGNAL(quit()), this, SIGNAL(quit()), Qt::QueuedConnection);
    QObject::connect(m_input, SIGNAL(input(int)), this, SLOT(userInput(int)), Qt::QueuedConnection);
    m_inputThread->start();

    m_uid = uid;

    /// Initialize 3G/2G RSSI meter string
    m_3gRssiString[0] = L'\u2581';
    m_3gRssiString[1] = L'\u2582';
    m_3gRssiString[2] = L'\u2583';
    m_3gRssiString[3] = L'\u2585';
    m_3gRssiString[4] = L'\u2586';
    m_3gRssiString[5] = L'\u2588';

    m_3gRssiCoarse = 99;    ///< 99 == Disconnected
    m_3gRssi       = 99;    ///< 99 == Unknown
    m_networkType  = 0;     ///< 0  == Disconnected(?)

    m_rssiCoord.setX(MAX_COLS - 20);
    m_rssiCoord.setY(0);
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
    atexit(endCurses);          ///< Make sure endCurses() is called when program ends.
    curs_set(0);                ///< Disable cursor
//    curses_started = true;

    //drawFrame("AP " + m_uid, 0, 0, LINES-1, COLS-1);
    drawFrame();

    m_selectedTab = 0;

//#ifndef Q_OS_WIN32
//    /// SIGTERM signal handler
//    struct sigaction term;

//    term.sa_handler = UI::termSignalHandler;
//    sigemptyset(&term.sa_mask);
//    term.sa_flags |= SA_RESTART;

//    if (sigaction(SIGTERM, &term, 0) <= 0)
//    {
//        if (!::socketpair(AF_UNIX, SOCK_STREAM, 0, sigtermFd))
//        {
//    //       qFatal("Couldn't create TERM socketpair");
//           m_sigTerm = new QSocketNotifier(sigtermFd[1], QSocketNotifier::Read, this);
//           connect(m_sigTerm, SIGNAL(activated(int)), this, SLOT(handleSigTerm()));
//        }
//    }
//#endif

    /// Start the input loop
    emit startUserInput();
}

UI::~UI()
{
    /// Disconnect quit signal
    QObject::disconnect(m_input, SIGNAL(quit()), this, SIGNAL(quit()));
    m_input->stopInputLoop();
    m_inputThread->quit();
    if(!m_inputThread->wait(5000))
    {
        /// Force quit thread
        m_inputThread->terminate();
        m_inputThread->wait();
    }
    endCurses();
}

void UI::addTab(UiTab *tab)
{
    tab->setParent(this);
    /// Connect the signal that is used to command the ui to draw the outer frame of the screen
    QObject::connect(tab, SIGNAL(drawFrame()), this, SLOT(drawFrame()));
    /// If this is the first tab added, we need to select it
    if(m_tabs.isEmpty()) tab->select();
    m_tabs.append(tab);
}

void UI::input3gStatus(int rssiCoarse, int rssi, int networkType)
{
    m_3gRssiCoarse = rssiCoarse;
    m_3gRssi = rssi;
    m_networkType = networkType;
}

//void UI::drawFrame(QByteArray header, int startrow, int startcol, int endrow, int endcol)
void UI::drawFrame()
{
    int startrow = 0, startcol = 0;
    mvaddch(startrow,startcol,CORNER);
    for (int i = startcol + 1; i < MAX_COLS; i++)
    {
        addch(HLINE);
    }
    addch(CORNER);
    for (int i = startrow +1; i < MAX_ROWS; i++) 
    {
        mvaddch(i,startcol,VLINE);
        mvaddch(i,MAX_COLS,VLINE);
    }
    mvaddch(MAX_ROWS,startcol,CORNER);
    for (int i = startcol + 1; i < MAX_COLS; i++)
    {
        addch(HLINE);
    }
    addch(CORNER);

    /// Print the UID on the top of the screen
    move(startrow, (MAX_COLS / 2) - (m_uid.length() / 2));
    attron(A_BOLD);
    addnstr(m_uid.data(), m_uid.length());
    attroff(A_BOLD);

    move(MAX_ROWS, 2);
    /// Print the tab names to the bottom of the screen
    for(int i = 0; (i < m_tabs.size()) && (i < (MAX_COLS / 12)); i++)
    {
        addch(VLINE);
        attron(A_UNDERLINE);
        /// Draw the current tab name in bold
        if(i == m_selectedTab)
        {
            attron(A_BOLD);
            addQStr(m_tabs.at(i)->name());
//            addstr(m_tabs.at(i)->name().data());
            attroff(A_BOLD);
        }
        else
        {
            addQStr(m_tabs.at(i)->name());
//            addstr(m_tabs.at(i)->name().data());
        }
        attroff(A_UNDERLINE);
        addch(VLINE);
    }

    draw3gStatus();

    refresh();
}


void UI::draw3gStatus()
{
    move(m_rssiCoord.y(), m_rssiCoord.x());
    addch(VLINE);
    /// Print the network type char
    switch(m_networkType)
    {
        default:
        case 0:
            addstr("Dsc ");
            break;

        case 1:
            addstr("2G* ");
            break;

        case 2:
            addstr("2G  ");
            break;

        case 3:
            addstr("E * ");
            break;

        case 4:
            addstr("E   ");
            break;

        case 5:
            addstr("3G* ");
            break;

        case 6:
            addstr("3G  ");
            break;

        case 7:
            addstr("H * ");
            break;

        case 8:
            addstr("H   ");
            break;

        case 9:
            addstr("H+* ");
            break;

        case 10:
            addstr("H+  ");
            break;
    }

    /// Print the rssi meter
    addch(VLINE);
    if(m_3gRssiCoarse == 99)
    {
        /// Print an empty string when disconnected
        addstr("       ");
    }
    else
    {
        attron(A_UNDERLINE);
        addnwstr(m_3gRssiString, m_3gRssiCoarse + 1);
        attroff(A_UNDERLINE);
        /// Print padding spaces
        for(int i = 5; i > m_3gRssiCoarse; i--)
        {
            addch(' ');
        }
    }
    addch(VLINE);
    //addch(' ');

    /// Print the actual RSSI value
    if(m_3gRssi == 99)
    {
        /// No RSSI, print empty string
        addstr("XXXX");
    }
    else
    {
        /// Convert the raw value to an actual rssi value
        int rssi = -113 + (m_3gRssi * 2);
        addstr(QByteArray::number(rssi).data());
        /// Print padding
        for(int i = 4; i >= QByteArray::number(rssi).size(); i--)
        {
            addch(' ');
        }
    }

    addch(VLINE);
}


void UI::userInput(int key)
{
    /// First we pass the input to the selected tab
    if(m_tabs.at(m_selectedTab)->input(key))
    {
        return;
    }
    /// If the tab didn't consume the input we check the input here
    switch(key)
    {
        /* This is consumed in the input thread itself
        case CTRL_X:
            emit quit();
            break;*/
        case '\t':          ///< TAB
            changeTab(true);
            break;
        case 0541:      ///< Shift-TAB
            changeTab(false);
            break;
        default:
            break;
    }
}


void UI::changeTab(bool forward)
{
    /// Unselect current tab
    m_tabs.at(m_selectedTab)->unselect();
    /// Change selected tab according to the forward parameter
    if(forward)
    {
        m_selectedTab++;
        if(m_selectedTab >= m_tabs.size()) m_selectedTab = 0;
    }
    else
    {
        m_selectedTab--;
        if(m_selectedTab < 0) m_selectedTab = m_tabs.size() - 1;
    }
    /// Select new tab
    m_tabs.at(m_selectedTab)->select();
    /// Draw tab static content
    m_tabs.at(m_selectedTab)->drawBackground();
    /// Draw the frame
    drawFrame();
}


void UI::addQStr(const QString &str)
{
    wchar_t temp[str.size()];
    str.toWCharArray(temp);
    addnwstr(temp, str.size());
}


/**
 * This will exit curses mode and return the console to the usual
 * line-oriented input/output mode.  If it is called when curses
 * mode is not in effect, it will have no effect.
 */
void endCurses()
{
    /// Clear screen first
    clear();
    refresh();
    if (/*curses_started &&*/ !isendwin()) endwin();
}


//void UI::termSignalHandler(int)
//{
//    char a = 1;
//    ::write(sigtermFd[0], &a, sizeof(a));
//}

//void UI::handleSigTerm()
//{
//    m_sigTerm->setEnabled(false);
//    char tmp;
//    ::read(sigtermFd[1], &tmp, sizeof(tmp));

//    m_input->stopInputLoop();
//    emit quit();

////    m_sigTerm->setEnabled(true);
//}

