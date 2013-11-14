#include "backenduitab.h"
#if defined(Q_WS_QWS)
#include <curses.h>
#else
#include <ncursesw/ncurses.h>
#endif

BackendUiTab::BackendUiTab() : UiTab("Backend")
{
    m_pendingRequestsCoord.setX(2);
    m_pendingRequestsCoord.setY(2);

    m_runningRequestsCoord.setX(50);
    m_runningRequestsCoord.setY(2);
}

void BackendUiTab::backendStatus(const QList<RestRequest*> &pendingRequests, const QList<RestRequest *> &runningRequests)
{
    drawBackground();
    drawData(pendingRequests, runningRequests);
}

void BackendUiTab::drawBackground()
{
    /// Don't do anything if this tab isn't selected
    if(!m_selected) return;
    /// Clear old data from screen
    clear();

    move(m_pendingRequestsCoord.y(), m_pendingRequestsCoord.x());
    addstr("Pending REST requests: ");

    move(m_runningRequestsCoord.y(), m_runningRequestsCoord.x());
    addstr("Running REST requests: ");

}

void BackendUiTab::drawData(const QList<RestRequest*> &pendingRequests, const QList<RestRequest *> &runningRequests)
{
    /// Don't do anything if this tab isn't selected
    if(!m_selected) return;

    /// Print the request counts
    move(m_pendingRequestsCoord.y(), m_pendingRequestsCoord.x() + 23);
    addstr(QByteArray::number(pendingRequests.size()).data());

    move(m_runningRequestsCoord.y(), m_runningRequestsCoord.x() + 23);
    addstr(QByteArray::number(runningRequests.size()).data());

    /// Print the request types
    for(int i = 0; i < pendingRequests.size() && (m_pendingRequestsCoord.y() + 2 + i) < MAX_ROWS; i++)
    {
        move(m_pendingRequestsCoord.y() + 2 + i, m_pendingRequestsCoord.x());
        addstr(QByteArray::number(i + 1).data());
        addstr(": Request type ");
        UI::addQStr(pendingRequests.at(i)->requestTypeToString());
//        addstr(pendingRequests.at(i)->requestTypeToString().toAscii().data());
    }

    for(int i = 0; i < runningRequests.size() && (m_pendingRequestsCoord.y() + 2 + i) + 1 < MAX_ROWS; i++)
    {
        move(m_runningRequestsCoord.y() + 2 + i, m_runningRequestsCoord.x());
        addstr(QByteArray::number(i + 1).data());
        addstr(": Request type ");
        UI::addQStr(runningRequests.at(i)->requestTypeToString());
//        addstr(runningRequests.at(i)->requestTypeToString().toAscii().data());
    }
    /// Draw the frame
    emit drawFrame();
}

bool BackendUiTab::input(int key)
{
    Q_UNUSED(key);
    return false;
}
