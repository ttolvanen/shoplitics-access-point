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
    m_commTimer         = new QTimer(this);
    m_commTimer->setSingleShot(true);
    m_commTimeout       = TIMER_TIMEOUT;

    connect(m_mpipe, SIGNAL(messageReceived(MPipeMessage)), this, SLOT(messageReceived(MPipeMessage)));
    connect(m_commTimer, SIGNAL(timeout()), this, SLOT(communicationTimeout()));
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
        return;
    }
    /// Check if mpipe is already reserved for this comm object (is there a possibility for deadlock or some other bug here?)
    if(m_activeCommObject == sender)
    {
        reserved = true;
    }
    else
    {
        int timeoutCount = 0;
        while(m_mpipeReserved)
        {
            if(timeoutCount++ > 5)
            {
                reserved = false;
                return;
            }
            /// Go to event loop
            /// @todo Check if the timeout actually works or is the value ignored when WaitForMoreEvents flag is used?
            QCoreApplication::processEvents(QEventLoop::WaitForMoreEvents, MPIPE_TIMEOUT);
        }
        m_mpipeReserved = true;
        /// Set active communication object
        m_activeCommObject = sender;
        /// Set response callback
        QObject::connect(this, SIGNAL(messageToActiveCommObject(MPipeMessage)), sender, SLOT(messageHandler(MPipeMessage)));
        /// Set error callback
        QObject::connect(this, SIGNAL(error(Client::ErrorCode)), sender, SLOT(errorHandler(Client::ErrorCode)));
        /// Start communication timer
        m_commTimeout = timeout;
        m_commTimer->start(m_commTimeout);
        reserved = true;
    }
}

void DASH7Client::releaseMPipe(const QObject* commObj)
{
    if(m_activeCommObject == commObj || m_activeCommObject == NULL)
    {
        /// Stop the communication timer
        m_commTimer->stop();
        m_commTimeout = TIMER_TIMEOUT;
        /// Disconnect callbacks
        this->disconnect(SIGNAL(messageToActiveCommObject(MPipeMessage)));
        this->disconnect(SIGNAL(error(Client::ErrorCode)));
        /// Set active communication object to NULL
        m_activeCommObject = NULL;
        m_mpipeReserved = false;
    }
}

bool DASH7Client::sendMessage(const QObject* sender, MPipeMessage& message)
{
//    if(m_test.isValid())
//    {
//        qDebug() << "msecs elapsed: " << m_test.elapsed();
//        m_test.invalidate();
//    }

    /// Check if mpipe is open
    if(!m_mpipe->isOpen())
    {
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
            return false;
        }
        if(m_mpipe->sendMessage(message))       /// Send the message
        {
            /// Message successfully sent
            m_commTimer->start(m_commTimeout);  /// (Re)start the communication timer
            return true;
        }
        else
        {
            /// Failed to send the message
            return false;
        }
    }
    /// mpipe unreserved or reserved by someone else
    /// @note You will only get here if there is a bug in your code, you must ALWAYS call reserveMPipe
    /// (that returns false after timeout if the mpipe is already reserved) before communicating
    return false;
}

void DASH7Client::messageReceived(const MPipeMessage& msg)
{
//    qDebug() << "Received message DirID: " << QString::number(data.DirectiveID(), 16) << " DirCMD: " << QString::number(data.DirectiveCMD(), 16);
    /// First check if we received an logger message
    if(msg.DirectiveID() == ALP::DirID_Logger)
    {
        emit logEvent("DASH7Client: Received a logger message: " + msg.payload());
        qDebug() << "DASH7Client: Received a logger message: " << msg.payload();
        /// Forward message to Controller
        emit messageToController(msg);
    }
    /// Announcement of file messages should be sent straight to the Controller
    else if(msg.DirectiveID() == ALP::DirID_Response && msg.DirectiveCMD() == ALP::DirCMD_AnnouncementOfFile)
    {
        Client::SleeperThread::msleep(50);
        emit logEvent("DASH7Client: Received an announcement of file message: " + msg.payload());
//        m_test.restart();
//        /// @todo Should this message have its own signal?
//        emit messageToController(msg);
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
    qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ": Error. Timeout while waiting for response";
    emit error(Client::Timeout);
    releaseMPipe(m_activeCommObject);
}

void DASH7Client::shutdown()
{
    emit shutdownCalled();
}
