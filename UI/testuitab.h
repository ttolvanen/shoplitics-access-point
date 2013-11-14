#ifndef TESTUITAB_H
#define TESTUITAB_H

#include "uitab.h"
#include "ui.h"

class TestUiTab : public UiTab
{
    Q_OBJECT
public:
    TestUiTab();

public slots:
    void drawBackground();
    bool input(int key)
    { 
        Q_UNUSED(key);
        return false;
    }
};

#endif // TESTUITAB_H
