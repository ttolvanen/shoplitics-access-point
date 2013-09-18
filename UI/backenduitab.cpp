#include "backenduitab.h"

BackendUiTab::BackendUiTab()
{
    m_pendingRequestsCoord.setX(2);
    m_pendingRequestsCoord.setY(2);

    m_runningRequestsCoord.setX(50);
    m_runningRequestsCoord.setY(2);
}

void BackendUiTab::backendStatus(QList<RestRequest*> *pendingRequests, QList<RestRequest *> *runningRequests)
{
    drawBackground();
    drawData(pendingRequests, runningRequests);
}

void BackendUiTab::drawBackground()
{
    /// Don't do anything if this tab isn't selected
    if(!m_selected) return;
    /// Clear old data from screen
    erase();

    move(m_pendingRequestsCoord.y(), m_pendingRequestsCoord.y());
    addstr("Pending REST requests: ");
    addstr(QByteArray::number(m_pendingRequestCount).data());

    move(m_runningRequestsCoord.y(), m_runningRequestsCoord.x());
    addstr("Running REST requests: ");
    addstr(QByteArray::number(m_runningRequests->size()).data());

    for(int i = 0; i < runningRequests->size(); i++)
    {
        move(runningRequestsY + 2 + i, runningRequestsX);
        addstr(QByteArray::number(i + 1).data());
        addstr(": Request type ");
        addstr(runningRequests->at(i)->requestTypeToString().toAscii().data());
    }
    /// Call the drawFrame method of the parent object, if it is set
    UI *parent = qobject_cast<UI*>(this->parent());
    if(parent)
    {
        parent->drawFrame();
    }
}

void BackendUiTab::drawData(QList<RestRequest*> *pendingRequests, QList<RestRequest*> *runningRequests)
{
    
}

bool input(int key)
{
    Q_UNUSED(key);
    return false;
}
