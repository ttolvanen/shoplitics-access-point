#include "dash7client.h"

#define TIMER_TIMEOUT 2000
#define MPIPE_TIMEOUT 1000

#if QT_VERSION >= 0x040700
DASH7Client::DASH7Client(MPipe *mpipe, QElapsedTimer* uptime, QObject *parent) : QObject(parent)
#else
DASH7Client::DASH7Client(MPipe *mpipe, QObject *parent) : QObject(parent)
#endif
{
    m_activeCommObject  = NULL;
    m_mpipe             = mpipe;
#if QT_VERSION >= 0x040700
    m_uptime            = uptime;
#endif
    m_mpipeReserved     = false;
//    m_commTimer         = new QTimer(this);
//    m_commTimer->setSingleShot(true);
    m_commTimeout       = TIMER_TIMEOUT;
#ifdef Q_OS_UNIX
    m_reservedTime.tv_nsec = 0;
    m_reservedTime.tv_sec  = 0;
#endif

    m_responseTimeoutCount = 0;
    connect(m_mpipe, SIGNAL(messageReceived(MPipeMessage)), this, SLOT(messageReceived(MPipeMessage)));
//    connect(m_commTimer, SIGNAL(timeout()), this, SLOT(communicationTimeout()));
}

DASH7Client::~DASH7Client()
{
}

void DASH7Client::reserveMPipe(const QObject* sender, int timeout, bool& reserved)
{
    /// Check if mpipe is open
    if(!m_mpipe->isOpen())
    {
        reserved = false;
#ifdef USE_UI
        emit rawOutput("DASH7Client: Could not reserve MPipe. MPipe was closed!");
#else
        qDebug() << "DASH7Client: Could not reserve MPipe. MPipe was closed!";
#endif
        return;
    }
    /// Check if mpipe is already reserved for this comm object (is there a possibility for deadlock or some other bug here?)
    if(m_activeCommObject == sender)
    {
        reserved = true;
        m_mpipeReserved = true;
    }
    else
    {
        int timeoutCount = 0;
#ifdef Q_OS_UNIX
        /// Get current time
        timespec currentTime;
        clock_gettime(CLOCK_MONOTONIC, &currentTime);
#endif
        while(m_mpipeReserved
#ifdef Q_OS_UNIX
              && m_reservedTime.tv_sec + 20 < currentTime.tv_sec)
#else
            )
#endif
        {
            if(timeoutCount++ > 5)
            {
                reserved = false;
#ifdef USE_UI
                emit rawOutput("DASH7Client: Could not reserve MPipe, timeout while waiting for MPipe to be released!");
#else
                qDebug() << "DASH7Client: Could not reserve MPipe, timeout while waiting for MPipe to be released!";
#endif
                return;
            }
#ifdef USE_UI
            emit rawOutput("DASH7Client: MPipe was already reserved to someone else, waiting for it to get released");
#else
            qDebug() << "DASH7Client: MPipe was already reserved to someone else, waiting for it to get released";
#endif
            /// Go to event loop
            QCoreApplication::processEvents(QEventLoop::AllEvents, MPIPE_TIMEOUT);
#ifdef Q_OS_UNIX
            clock_gettime(CLOCK_MONOTONIC, &currentTime);
#endif
        }
        m_mpipeReserved = true;
#ifdef Q_OS_UNIX
        /// Update m_reservedTime
        clock_gettime(CLOCK_MONOTONIC, &m_reservedTime);
#endif
        /// Set active communication object
        m_activeCommObject = sender;
        /// Set response callback
        QObject::connect(this, SIGNAL(messageToActiveCommObject(MPipeMessage)), sender, SLOT(messageHandler(MPipeMessage)));
        /// Set error callback
        QObject::connect(this, SIGNAL(error(Client::ErrorCode)), sender, SLOT(errorHandler(Client::ErrorCode)));
        /// Start communication timer
        m_commTimeout = timeout;
//        m_commTimer->start(m_commTimeout);
        m_commTimer.start(m_commTimeout, this);
        reserved = true;
    }
}

void DASH7Client::releaseMPipe(const QObject* commObj)
{
    if(m_activeCommObject == commObj || m_activeCommObject == NULL)
    {
//        qDebug() << "DASH7Client: MPipe successfully released!";
        /// Stop the communication timer
        m_commTimer.stop();
        m_commTimeout = TIMER_TIMEOUT;
#ifdef Q_OS_UNIX
        m_reservedTime.tv_nsec = 0;
        m_reservedTime.tv_sec  = 0;
#endif
        /// Disconnect callbacks
        QObject::disconnect(this, SIGNAL(messageToActiveCommObject(MPipeMessage)), commObj, SLOT(messageHandler(MPipeMessage)));
        QObject::disconnect(this, SIGNAL(error(Client::ErrorCode)), commObj, SLOT(errorHandler(Client::ErrorCode)));
//        this->disconnect(SIGNAL(messageToActiveCommObject(MPipeMessage)));
//        this->disconnect(SIGNAL(error(Client::ErrorCode)));
        /// Set active communication object to NULL
        m_activeCommObject = NULL;
        m_mpipeReserved = false;
    }
    else
    {
#ifdef USE_UI
        emit rawOutput("DASH7Client: Could not release MPipe, it was reserved to someone else!");
#else
        qDebug() << "DASH7Client: Could not release MPipe, it was reserved to someone else!";
#endif
    }
}

bool DASH7Client::sendMessage(const QObject* sender, MPipeMessage& message)
{
    /// Check if mpipe is open
    if(!m_mpipe->isOpen())
    {
#ifdef USE_UI
        emit rawOutput("DASH7Client: Could not send message, MPipe was closed!");
#else
        qDebug() << "DASH7Client: Could not send message, MPipe was closed!";
#endif
        /// @todo Should the mpipe be released if disconnected?
        return false;
    }
    /// Check if the mpipe was reserved by the sender
    if(sender == m_activeCommObject)
    {
        /// Check if reserveMPipe has been called.
        if(!m_mpipeReserved)
        {
            /// If not, return false;
#ifdef USE_UI
            emit rawOutput("DASH7Client: Could not send message, MPipe was not reserved!");
#else
            qDebug() << "DASH7Client: Could not send message, MPipe was not reserved!";
#endif
            return false;
        }
        if(m_mpipe->sendMessage(message))       /// Send the message
        {
            /// Message successfully sent
            m_commTimer.start(m_commTimeout, this);
            return true;
        }
        else
        {
#ifdef USE_UI
            emit rawOutput("DASH7Client: Could not send message!");
#else
            qDebug() << "DASH7Client: Could not send message!";
#endif
            /// Failed to send the message
            return false;
        }
    }
#ifdef USE_UI
    emit rawOutput("DASH7Client: Could not send message, MPipe reserved to someone else!");
#else
    qDebug() << "DASH7Client: Could not send message, MPipe reserved to someone else!";
#endif
    /// mpipe unreserved or reserved by someone else
    /// @note You will only get here if there is a bug in your code, you must ALWAYS call reserveMPipe
    /// (that returns false after timeout if the mpipe is already reserved) before communicating
    return false;
}

bool DASH7Client::reset()
{
#ifdef USE_UI
    emit rawOutput("DASH7Client: Trying to reset the uC");
#else
    qDebug() << "DASH7Client: Trying to reset the uC";
#endif
    m_responseTimeoutCount = 0;
    m_mpipe->close();
    Client::SleeperThread::msleep(10);
    m_mpipe->open();
    bool retval = m_mpipe->reset();
#ifdef USE_UI
    if(!retval) emit rawOutput("DASH7Client: Reset failed");
#else
    if(!retval) qDebug() << "DASH7Client: Reset failed";
#endif
    Client::SleeperThread::msleep(2000);
    return retval;
}

bool DASH7Client::turnOffRadio()
{
#ifdef USE_UI
    emit rawOutput("DASH7Client: Turning off the uC");
#else
    qDebug() << "DASH7Client: Turning off the uC";
#endif
    m_responseTimeoutCount = 0;

    bool retval = m_mpipe->clearResetPin();
#ifdef USE_UI
    if(!retval) emit rawOutput("DASH7Client: Radio Turn off failed");
#else
    if(!retval) qDebug() << "DASH7Client: Radio Turn off failed";
#endif
    return retval;
}

void DASH7Client::messageReceived(const MPipeMessage& msg)
{
    /// Reset timeout counter
    m_responseTimeoutCount = 0;

    /// First check if we received an logger message
    if(msg.directiveId() == ALP::DirID_Logger)
    {
//        emit logEvent("DASH7Client: Received a logger message: " + msg.payload());
        /// Forward message to Controller
        emit messageToController(msg);
    }
    /// Announcement of file messages should be sent straight to the Controller
    else if(msg.directiveId() == ALP::DirID_Response && msg.directiveCmd() == ALP::DirCMD_AnnouncementOfFile)
    {
        emit announcementOfFile(msg);
    }
    else
    {
        /// If the message was not a logger or aof message relay it to somewhere
        /// @todo Some messages should probably be handled here or at least somewhere else than the active comm object (or the controller?)!
        if(m_activeCommObject == NULL)
        {
            /// No active communication object, send message to controller
            emit messageToController(msg);
        }
        else
        {
            /// Relay message to active communication object
            emit messageToActiveCommObject(msg);
        }
    }
}

void DASH7Client::communicationTimeout()
{
#ifdef USE_UI
    emit rawOutput("DASH7Client error: Timeout while waiting for a response message");
#else
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ": Error. Timeout while waiting for response";
#endif
    if(++m_responseTimeoutCount > MAXRESPONSETIMEOUTS)
    {
        emit logEvent(Client::ErrorEvent, "Resetting CC430", "No response from MPipe after " + QString::number(m_responseTimeoutCount) + "tries");
        /// Send reset sequence to the uC
        reset();
    }
    emit error(Client::Timeout);
//    releaseMPipe(m_activeCommObject);
}


void DASH7Client::timerEvent(QTimerEvent *event)
{
    /// This check is most likely unnecessary
    if(event->timerId() == m_commTimer.timerId())
    {
        m_commTimer.stop();
        this->communicationTimeout();
    }
    else
    {
        QObject::timerEvent(event);
    }
}
