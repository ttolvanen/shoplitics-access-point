#include "userinput.h"
#if defined(Q_WS_QWS)
#include <curses.h>
#else
#include <ncursesw/ncurses.h>
#endif

#define CTRL_X 24


UserInput::UserInput(QObject *parent) : QObject(parent)
{
    m_done = false;
}

void UserInput::inputLoop()
{
    int key;
    m_done = false;
    while (!m_done)
    {
        /// Set input timeout
        timeout(1000);
        key = getch();
        /// Consume only the exit keypress here, send everything else to the UI class
        if(key == CTRL_X)
        {
            emit quit();
            m_done = true;
        }
        else if(key != ERR)
        {
            emit input(key);
        }
    }
    qDebug() << "Exiting eventloop";
}

void UserInput::stopInputLoop()
{
    m_done = true;
}

