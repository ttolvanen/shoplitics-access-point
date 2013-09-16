#ifndef UI_H
#define UI_H

#include <QObject>
#include <ncurses.h>

class UI : public QObject
{
public:
    UI();

private slots:

private:
    int selectedTab;
};

#endif // UI_H
