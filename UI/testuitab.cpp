#include "testuitab.h"
#include "ncurses.h"

TestUiTab::TestUiTab() : UiTab("Test"){}

void TestUiTab::drawBackground()
{
    if(!m_selected) return;
    /// Clear old data from screen
    erase();
    /// Just write something in the middle of the screen
    int x, y;
    x = MAX_COLS / 2;
    y = MAX_ROWS / 2;
    move(y, x);
    addstr("TEST TEST");

    emit drawFrame();
}
