#ifndef BACKENDUITAB_H
#define BACKENDUITAB_H

#include "uitab.h"

class BackendUiTab : public UiTab
{
Q_OBJECT
public:
    BackendUiTab();

private slots:
    void backendStatus(QList<RestRequest*> *pendingRequests, QList<RestRequest *> *runningRequests);
    void drawBackground();
public slots:
    bool input(int key);

private:
    /// screen coordinates for data
    QPoint m_pendingRequestsCoord;

    QPoint m_runningRequestsCoord;
};

#endif // BACKENDUITAB_H
