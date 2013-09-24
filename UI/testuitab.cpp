#include "testuitab.h"
#include <ncursesw/ncurses.h>

TestUiTab::TestUiTab() : UiTab("Test"){}

void TestUiTab::drawBackground()
{
    if(!m_selected) return;
    /// Clear old data from screen
    clear();
    /// Just write something in the middle of the screen
    int x, y;
    x = MAX_COLS / 2;
    y = MAX_ROWS / 2;
    move(y, x);
    addstr("TEST TEST   ");

    QString temp("ÄÖÄÖÄÖ ULIULI");
    UI::addQStr(temp);


    addstr("PIMPELIPOM");

    move(y + 1, x);

    cchar_t rssi = {0, {L'\u2581', L'\u2583', L'\u2585', L'\u2587', L'\u2588'} };
//    wchar_t rssi[] = {L'\u2581', L'\u2583', L'\u2585', L'\u2587', L'\u2588'};
    add_wch(&rssi);
    //QVector<uint> temp2 = temp.toUcs4();
    //unsigned long temp3[temp2.size()+1];
    //int i;
    //for(i = 0; i < temp2.size(); i++)
    //{
        //temp3[i] = (unsigned long)temp2[i];
    //}
    //temp3[i] = '\0';

////    QByteArray temp2 = temp.toUtf8();
    //addchstr(temp3);

    emit drawFrame();
}
