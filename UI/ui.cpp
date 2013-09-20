
#include "ui.h"
#include <ncurses.h>

void endCurses();

UI::UI(const QByteArray &uid)
{
    m_inputThread = new QThread(this);
    m_input       = new UserInput();
    m_input->moveToThread(m_inputThread);
    QObject::connect(this, SIGNAL(startInput()), m_input, SLOT(inputLoop()), Qt::QueuedConnection);
    QObject::connect(m_input, SIGNAL(quit()), this, SIGNAL(quit()), Qt::QueuedConnection);
    QObject::connect(m_input, SIGNAL(input(int)), this, SLOT(input(int)), Qt::QueuedConnection);
    m_inputThread->start();

    m_uid = uid;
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

    beaconsX = 2;
    beaconsY = 25;

    tagsX    = 55;
    tagsY    = 25;

    /// Start the input loop
    emit startInput();
}

UI::~UI()
{
    m_inputThread->quit();
    m_inputThread->wait();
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

//void UI::drawFrame(QByteArray header, int startrow, int startcol, int endrow, int endcol)
void UI::drawFrame()
{
    int startrow = 0, startcol = 0;
    mvaddch(startrow,startcol,ACS_ULCORNER);
    for (int i = startcol + 1; i < MAX_COLS; i++)
    {
        addch(ACS_HLINE);
    }
    addch(ACS_URCORNER);
    for (int i = startrow +1; i < MAX_ROWS; i++) 
    {
        mvaddch(i,startcol,ACS_VLINE);
        mvaddch(i,MAX_COLS,ACS_VLINE);
    }
    mvaddch(MAX_ROWS,startcol,ACS_LLCORNER);
    for (int i = startcol + 1; i < MAX_COLS; i++)
    {
        addch(ACS_HLINE);
    }
    addch(ACS_LRCORNER);

    /// Print the UID on the top of the screen
    move(startrow, (MAX_COLS / 2) - (m_uid.length() / 2));
    attron(A_BOLD);
    addnstr(m_uid.data(), m_uid.length());
    attroff(A_BOLD);

    move(MAX_ROWS, 2);
    /// Print the tab names to the bottom of the screen
    for(int i = 0; (i < m_tabs.size()) && (i < (MAX_COLS / 12)); i++)
    {
        addch(ACS_VLINE);
        attron(A_UNDERLINE);
        /// Draw the current tab name in bold
        if(i == m_selectedTab)
        {
            attron(A_BOLD);
            addstr(m_tabs.at(i)->name().data());
            attroff(A_BOLD);
        }
        else
        {
            addstr(m_tabs.at(i)->name().data());
        }
        attroff(A_UNDERLINE);
        addch(ACS_VLINE);
    }

    refresh();
}




void UI::input(int key)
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
        case KEY_BTAB:      ///< Shift-TAB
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

/**
 * This will exit curses mode and return the console to the usual
 * line-oriented input/output mode.  If it is called when curses
 * mode is not in effect, it will have no effect.
 */
void endCurses()
{
    if (/*curses_started &&*/ !isendwin()) endwin();
}


