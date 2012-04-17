#ifndef DASH7BROWSER_H
#define DASH7BROWSER_H

#include <QMainWindow>
#include <QByteArray>
#include <QFile>
#include <QMutex>
#include <QtConcurrentRun>
#include <QSemaphore>
#include <QThread>
#include <QMutexLocker>
#include <QTimer>
#include <QtDBus/QDBusConnection>
#include <qextserialport.h>
#include "mpipe.h"
#include "mpipemessage.h"
#include "filesystemmessages.h"
#include "queryapimessages.h"
#include "responsemessages.h"
#include "systemapimessages.h"
#include "qwidgetlayout.h"
//#include "clientinterface.h"

namespace Ui {
    class DASH7Browser;
}

class DASH7Browser : public QMainWindow
{
    Q_OBJECT

private slots:
    void msgReceived(QByteArray);
    void dataReceived(QByteArray);
    void connectSerialPort();
    void disconnectSerialPort();
    void sendMessageClicked();
    void applyClicked();
    void modeChanged(int);
    void localChanged(int);
    void getFileContents(int index);
    void prepareAndSendMessage(MPipeMessage*, quint8 seqNum);
    void enableIsfFileType();
    void refreshIsfTableWidget();

signals:
    void messageParsed(QByteArray);
    void sendData(const QByteArray&);
    void sendMessage(MPipeMessage*, quint8 seqNum);
    void startListening();

public:
    explicit DASH7Browser(QWidget *parent = 0);
    ~DASH7Browser();

private:
    Ui::DASH7Browser *ui;
    MPipe *_mpipe;
//    com::agaidi::Client *_clientInterface;
//    QDBusConnection *_dbusConn;
    MPipeMessage *_lastSentMsg;
    quint8 _seqNum;
//    QMutex *_remoteWaitMutex;
    /// @todo Look into QWaitCondition
    QSemaphore *_remoteWaitSemaphore;
    QMutex *_dataBufferMutex;
//    QThread _mpipeThread;
    QByteArray dataBuffer;

    BaudRateType getBaud(int index);
    QByteArray parseIsfTable(int fileID);
    void sendReadRequestToTag(quint64 tagID, quint8 fileID, ALP::FileBlock fb);
    void sendALPMessageToTag(quint64 tagID, MPipeMessage *alpMsg);
    bool rawModeParse(MPipeMessage* msg);
//    void nonRawModeParse(MPipeMessage* msg);
    void remoteModeParse(MPipeMessage* msg);
    void populateISFTable(quint8 id, quint16 offset, QByteArray readData);
    bool dataHeaderOK(char* data);
};

#endif // DASH7BROWSER_H
