#ifndef BACKENDUITAB_H
#define BACKENDUITAB_H

#include "uitab.h"
#include "ui.h"
#include "backendrestconnection.h"

class BackendUiTab : public UiTab
{
Q_OBJECT
public:
    BackendUiTab();

private slots:
    void backendStatus(const QList<RestRequest*> &pendingRequests, const QList<RestRequest *> &runningRequests);
    void drawData(const QList<RestRequest*> &pendingRequests, const QList<RestRequest *> &runningRequests);
public slots:
    void drawBackground();
    bool input(int key);

private:
    /// screen coordinates for data
    QPoint m_pendingRequestsCoord;

    QPoint m_runningRequestsCoord;
};

#endif // BACKENDUITAB_H
