#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include "basiccommunicationadaptor.h"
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

private slots:
    void tagListSelectionChanged(int rowNo);
    void queryForTags();
    void updateTag();
    void connectMPipe();
    void disconnectMPipe();
    void messageHandler(const MPipeMessage &receivedMsg);
    
private:
    Ui::MainWindow *ui;

    QTimer m_queryTimer;

    /// Client classes
    BasicCommunicationAdaptor *m_comm;
    BasicCommunication        *m_com;
    DASH7Client               *m_client;
    DASH7Server               *m_server;
    MPipe                     *m_mpipe;


    MPipe_System_NewSession *m_sessionMsg;
    MPipe_System_OpenRequest *m_requestMsg;
    MPipe_Query_PutCommand *m_commandMsg;
    MPipe_Query_PutDialog *m_dialogMsg;
    MPipe_Query_PutISFComp *m_isfCompMsg;
    MPipe_Query_PutISFCall *m_isfCallMsg;
    MPipe_System_CloseRequest *m_closeRequestMsg;
    MPipe_System_StartFlood *m_startFloodMsg;
};

#endif // MAINWINDOW_H
