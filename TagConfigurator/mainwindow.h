#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QCloseEvent>
#include <QFile>

//#include "basiccommunicationadaptor.h"
#include "basiccommunication.h"
#include "dash7client.h"
#include "dash7server.h"
#include "mpipe.h"

#include "mpipemessage.h"
#include "systemapimessages.h"
#include "queryapimessages.h"

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT
    
public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

    void toggleKeyEdits(bool state);

private slots:
    void tagListSelectionChanged(int rowNo);
    void queryButtonClicked();
    void motionSensorButtonClicked();
    bool queryForTags();
//    void updateTag();
    void connectMPipe();
    void disconnectMPipe();
    void messageHandler(const MPipeMessage &receivedMsg);
    void checkFactoryKeyValidity();
    void checkNewKeyValidity();
    void updateSelectedTag();
    void updateTime();
    void updateKey();
    void writeResult(const QString &tagID, uchar rssi, uchar fileID, int errorValue);
    void commError(Client::ErrorCode);

    void queryTimeout();
    void updateTimeout();

    void swapKeys();

    void closeEvent(QCloseEvent *event);

private:
    Ui::MainWindow *ui;

    QTimer m_queryTimer;
    QTimer m_updateTimer;

    /// Client classes
//    BasicCommunicationAdaptor *m_comm;
    BasicCommunication        *m_comm;
    DASH7Client               *m_client;
    DASH7Server               *m_server;
    MPipe                     *m_mpipe;


//    MPipe_System_NewSession *m_sessionMsg;
//    MPipe_System_OpenRequest *m_requestMsg;
//    MPipe_Query_PutCommand *m_commandMsg;
//    MPipe_Query_PutDialog *m_dialogMsg;
//    MPipe_Query_PutQuery *m_queryMsg;
//    MPipe_Query_PutISFComp *m_isfCompMsg;
//    MPipe_Query_PutISFCall *m_isfCallMsg;
//    MPipe_System_CloseRequest *m_closeRequestMsg;
//    MPipe_System_StartFlood *m_startFloodMsg;

    int m_queryState;
    int m_updateState;
};

#endif // MAINWINDOW_H
