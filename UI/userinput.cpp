#include "userinput.h"
#include <ncurses.h>

#define CTRL_X 24

UserInput::UserInput(QObject *parent) :
    QObject(parent)
{
}

void UserInput::inputLoop()
{
    char ch;
    bool done = false;
    while (!done)
    {
        ch = getch();
        if(ch != ERR) 
        {
            switch(ch) 
            {
                case CTRL_X:
                    emit quit();
                    done = true;
                    break;
                default:
                    break;
            }
        }
    }
}
