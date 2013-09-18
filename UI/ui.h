#ifndef UI_H
#define UI_H

#include <QObject>
#include <QList>
#include <QByteArray>
#include <QThread>

#include "userinput.h"
#include "uitab.h"
#include "backendrestconnection.h"

class UI : public QObject
{
    Q_OBJECT
public:
    UI(const QByteArray &uid);
    ~UI();

private slots:
    /// Data input slots
    void backendStatus(int pendingRequestCount, QList<RestRequest*> *runningRequests);
    /// @todo Create a separate class for this (and for the other core types as well)
    void rtlsCoreStatus(int beaconsHeardLastCycle, int tagsHeardLastCycleAverage);

public slots:
    /// This method draws the outer frame of the window
    void drawFrame();
    void changeTab(bool forward);
    void addTab(UiTab *tab);

signals:
    void startInput();
    void quit();

private:
    int m_selectedTab;
    QList<UiTab*> m_tabs;

    int MAX_COLS;
    int MAX_ROWS;

    QThread *m_inputThread;
    UserInput *m_input;

    QQueue<int> m_heardBeaconsList;
    QQueue<int> m_heardTagsList;

    QByteArray m_uid;

    /// Data input coordinates
    int pendingRequestsX;
    int pendingRequestsY;

    int runningRequestsX;
    int runningRequestsY;


    int beaconsX;
    int beaconsY;

    int tagsX;
    int tagsY;
};

#endif // UI_H
