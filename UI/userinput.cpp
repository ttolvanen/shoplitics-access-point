#include "userinput.h"
#if defined(Q_WS_QWS)
#include <curses.h>
#else
#include <ncursesw/ncurses.h>
#endif

#define CTRL_X 24


UserInput::UserInput(QObject *parent) : QObject(parent)
{
    /// Set input timeout
    timeout(1000);
}

void UserInput::inputLoop()
{
    int key;
    bool done = false;
    while (!done)
    {
        key = getch();
        /// Consume only the exit keypress here, send everything else to the UI class
        if(key == CTRL_X)
        {
            emit quit();
            done = true;
        }
        else if(key != ERR)
        {
            emit input(key);
        }
    }
}

