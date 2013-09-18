#ifndef UITAB_H
#define UITAB_H

#include <QObject>
#include <QPoint>

#include "ncurses.h"
#include "ui.h"

class UiTab : public QObject
{
Q_OBJECT
public slots:
    /// This method draws the static parts of the tab ui
    virtual void drawBackground() = 0;
    virtual bool input(int) = 0;
    void select()
    {
        m_selected = true;
    }

    void unselect()
    {
        m_selected = false;
    }
protected:
    bool m_selected;
};

#endif // UITAB_H
