#include "testuitab.h"
#if defined(Q_WS_QWS)
#include <curses.h>
#else
#include <ncursesw/ncurses.h>
#endif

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

    cchar_t test = {0, {L'\u2588'}};
    add_wch(&test);

    move(y + 2, x);
    wchar_t m_3gRssiString[] = {L'\u2581', L'\u2582', L'\u2583', L'\u2584', L'\u2585', L'\u2586', L'\u2587', L'\u2588'};
    attron(A_UNDERLINE);
    addnwstr(m_3gRssiString, 8);
    attroff(A_UNDERLINE);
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
