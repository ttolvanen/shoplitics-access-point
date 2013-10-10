#ifndef UI_H
#define UI_H

#define MAX_COLS 156
#define MAX_ROWS 47

//#define DS_LTEE  181 /* tee pointing right (double to single line) */
//#define DS_RTEE  198 /* tee pointing left (double to single line) */

#define VLINE '|'
#define HLINE '-'
#define CORNER '+'

#include <QObject>
#include <QList>
#include <QByteArray>
#include <QThread>
#include <QSocketNotifier>

#include "userinput.h"
#include "uitab.h"
#include "backendrestconnection.h"

class UI : public QObject
{
    Q_OBJECT
public:
    UI(const QByteArray &uid);
    ~UI();

    /// A helper method used to print Qt Strings
    static void addQStr(const QString &str);

//#ifndef Q_WS_WIN
//    static void termSignalHandler(int unused);
//#endif
private slots:
    /// Used to process input received from the input thread
    void userInput(int key);

    /// Used to draw the 3G status to the top right corner of the screen
    void draw3gStatus();

//#ifndef Q_WS_WIN
//    void handleSigTerm();
//#endif
public slots:
    /// This method draws the outer frame of the window
    void drawFrame();
    void changeTab(bool forward);
    void addTab(UiTab *tab);
    void input3gStatus(int rssiCoarse, int rssi, int networkType);

signals:
    void startUserInput();
    void quit();

private:
    int m_selectedTab;
    QList<UiTab*> m_tabs;

    QThread *m_inputThread;
    UserInput *m_input;

    QQueue<int> m_heardBeaconsList;
    QQueue<int> m_heardTagsList;

    QByteArray m_uid;

    wchar_t m_3gRssiString[6];
    int m_3gRssiCoarse;     ///< This is used when printing the rssi meter from the above string
    int m_3gRssi;
    int m_networkType;      ///< This is used to indicate which type of network we are connected to (GPRS, EDGE, 3G or HSDPA)
    QPoint m_rssiCoord;

//#ifndef Q_OS_WIN32
//    /// These are used to handle the SIGTERM signal
//    static int sigtermFd[2];
//    QSocketNotifier *m_sigTerm;
//#endif
};

#endif // UI_H
