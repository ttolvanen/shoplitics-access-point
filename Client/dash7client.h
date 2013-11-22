/// @todo This class should be refactored so, that the user could "subscribe" to different ALP DirIDs (& -CMDs?) instead of receiving ALL messages or NO messages at all

#ifndef CLIENT_H
#define CLIENT_H

#include <QObject>
#if QT_VERSION >= 0x040700
#include <QElapsedTimer>
#endif
#include <QMutex>
#include <QTimer>
#include <QBasicTimer>
#include <QCoreApplication>
#include "common.h"
#include "mpipemessage.h"
#include "filesystemmessages.h"
#include "queryapimessages.h"
#include "responsemessages.h"
#include "systemapimessages.h"
#include "mpipe.h"

#define MAXRESPONSETIMEOUTS 10

class DASH7Client : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString serialportName READ serialportName WRITE setSerialportName)
    Q_PROPERTY(qint64 uptime READ uptime)
public:
#if QT_VERSION >= 0x040700
    explicit DASH7Client(MPipe* mpipe, QElapsedTimer* uptime, QObject* parent = 0);
#else
    explicit DASH7Client(MPipe* mpipe, QObject* parent = 0);
#endif
    ~DASH7Client();

    inline QString serialportName() const { return m_mpipe->portName(); }
    inline void setSerialportName(const QString& name) { m_mpipe->setPortName(name); }

    inline qint64 uptime() const
    {
#if QT_VERSION >= 0x040700
        return m_uptime->elapsed();
#else
        return 0;
#endif
    }

signals:
    /// Relays messages directly to the Controller
    void messageToController(const MPipeMessage& message);
    /// Special case. Relays announcement of file messages directly to Controller
    void announcementOfFile(const MPipeMessage& message);

    /// Relays messages to the Active Communication object
    void messageToActiveCommObject(const MPipeMessage& message);
    /// Relays errors to the Active Communication object (& Controller?)
    void error(Client::ErrorCode);

    void logEvent(Client::EventType eventType, const QString &message, const QString &details);

    /// UI Signals
    void rawOutput(const QString &output) const;
//    void shutdownCalled();

public slots:
    /// Opens the mpipe serial connection
    inline bool openSerialport() { return m_mpipe->open(); }
    inline bool openSerialport(const QString& portName)
    {
        m_mpipe->setPortName(portName);
        return m_mpipe->open();
    }
    /// Closes the mpipe serial connection
    inline void closeSerialport()
    {
//        /// Release MPipe
//        releaseMPipe(m_activeCommObject);
        emit error(Client::Disconnected);
        m_mpipe->close();
    }

//    /// Shuts the Client software down by emitting the shutdownCalled signal that is connected to the QCoreApplication object's quit slot
//    void shutdown();

    /// These are used to reserve and release the mpipe before and after communication

    /// @note You need to reserve the mpipe before a message can be sent!
    /// @todo This method should be called directly instead of through a signal like now. I.e. The reserver parameter should be changed to be the return value
    /// @param[in] sender A pointer to the object that is reserving the mpipe
    /// @param[in] timeout A timeout value in milliseconds
    /// @param[out] reserved Used to indicate if the mpipe was successfully reserved
    void reserveMPipe(const QObject* commObj, int timeout, bool& reserved);
    void releaseMPipe(const QObject* commObj);

    /// Sends a message to the MPipe
    bool sendMessage(const QObject* sender, MPipeMessage& message);

    bool reset();
    bool turnOffRadio();

private slots:
    /// MPipe's messageReceived signal is connected to this slot
    void messageReceived(const MPipeMessage& data);
    /// The communication timer's timeout signal is connected to this slot
    void communicationTimeout();
    /// QBasicTimer event handler
    void timerEvent(QTimerEvent *event);

private:
    MPipe *m_mpipe;                     /// A pointer to the mpipe object
#if QT_VERSION >= 0x040700
    QElapsedTimer *m_uptime;            /// Used to calculate uptime when the uptime property is read
#endif
    /// @todo Do we need a separate boolean for this? Isn't checking the m_activeCommObject enough?
    bool m_mpipeReserved;               /// Used to check if the mpipe is reserved for communication
#ifdef Q_OS_UNIX
    timespec m_reservedTime;            /// Used to check when the MPipe was reseved (backup if m_commTimer fails)
#endif
    const QObject* m_activeCommObject;  /// Used to relay response messages to the correct object
//    QTimer *m_commTimer;                /// Used to release the MPipe if a timeout occurs
    QBasicTimer m_commTimer;            /// Used to release the MPipe if a timeout occurs
    int m_commTimeout;                  /// Used to store the timeout value given when reserveMPipe is called. This is used when the timer is restarted when a message is sent.

    int m_responseTimeoutCount;         /// Used to count the amount of times we have not received a response from the MPipe in a row. After X timeouts the reset method is called.
};

#endif // CLIENT_H
