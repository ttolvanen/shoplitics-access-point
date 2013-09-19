#ifndef UI_H
#define UI_H

#define MAX_COLS 157
#define MAX_ROWS 46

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
    /// Used to process input received from the input thread
    void input(int key);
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

    QThread *m_inputThread;
    UserInput *m_input;

    QQueue<int> m_heardBeaconsList;
    QQueue<int> m_heardTagsList;

    QByteArray m_uid;



    int beaconsX;
    int beaconsY;

    int tagsX;
    int tagsY;
};

#endif // UI_H
