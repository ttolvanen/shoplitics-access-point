#ifndef UI_H
#define UI_H

#include <QObject>
#include <QList>
#include <QByteArray>
#include <QThread>

#include "userinput.h"
#include "backendrestconnection.h"

class UI : public QObject
{
    Q_OBJECT
public:
    UI(const QByteArray &uid);
    ~UI();

private slots:
    /**
     * This routine draws a frame around a specified part of the console
     * screen, using special characters such as ACS_ULCORNER and ACS_VLINE.
     * The frame extends from startrow to endrow vertically and from
     * startcol to endcol horizontally.  (Rows and columns are numbered
     * starting from 0.)  Note that the interior of the frame extends
     * from startrow+1 to endrow-1 vertically and from startcol+1 to
     * endcol-1 horizontally.
     * It also prints a header text to the top middle of the frame
     */
    void drawFrame(QByteArray header, int startrow, int startcol, int endrow, int endcol);

    /// Data input slots
    void backendStatus(int pendingRequestCount, QList<RestRequest*> *runningRequests);
    /// @todo Create a separate class for this (and for the other core types as well)
    void rtlsCoreStatus(int beaconsHeardLastCycle, int tagsHeardLastCycleAverage);

signals:
    void startInput();
    void quit();

private:
    int selectedTab;

    int MAX_COLS;
    int MAX_ROWS;

    QThread *inputThread;
    UserInput *input;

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
