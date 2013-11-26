#ifndef COMMUNICATION_H
#define COMMUNICATION_H

#include <QObject>
#include <QDebug>
#include <QQueue>
#include <QTimer>
#include "common.h"
#include "mpipemessage.h"
#include "systemapimessages.h"
#include "queryapimessages.h"
#include "filesystemmessages.h"
#include "responsemessages.h"
#include "agaidiapimessages.h"

/// This Job object contains all the necessary messages that is needed to create and send different D7 radio messages
/// The class below (BasicCommunication) handles the creation and running of these Jobs
class Job : public QObject
{
    Q_OBJECT
public:
    enum JobType
    {
        unicastShellcommandJob   = 0x00,
        broadcastShellcommandJob = 0x01,
        readJob                  = 0x02,
        writeJob                 = 0x03,
        inventoryJob             = 0x04,
        customJob                = 0x05,
        none                     = 0xFF
    };

    enum JobState
    {
        building            = 0x01,   /// Obsolete?
        pending             = 0x02,
        waitingForResponse  = 0x03
    };

    Job()
    {
        this->m_jobTryCounter = 0;
        this->m_timeout = 2000;
        this->m_waitForRadioResponse = true;
    }

    Job(quint32 jobNumber, JobType type, JobState state, int timeout)
    {
        this->m_jobTryCounter = 0;
        this->m_jobNumber = jobNumber;
        this->m_type = type;
        this->m_state = state;
        this->m_timeout = timeout;
        this->m_waitForRadioResponse = true;
    }

    Job(quint32 jobNumber, JobType type, int timeout)
    {
        this->m_jobTryCounter = 0;
        this->m_jobNumber = jobNumber;
        this->m_type = type;
        this->m_state = building;
        this->m_timeout = timeout;
        this->m_waitForRadioResponse = true;
    }

    Job(quint32 jobNumber, JobType type, int timeout, bool waitForRadioResponse)
    {
        this->m_jobTryCounter = 0;
        this->m_jobNumber = jobNumber;
        this->m_type = type;
        this->m_state = building;
        this->m_timeout = timeout;
        this->m_waitForRadioResponse = waitForRadioResponse;
    }

    ~Job()
    {
        while(m_commMessages.count())
        {
            delete m_commMessages.dequeue();
        }
    }

    void connectCallbacks(QObject *caller)
    {
        /// Connect callback signals to the caller's slots or signals
        /// @note The callbacks should preferably implement only the slot OR the signal. Not both!
        /// @todo This callback system should probably be revamped somehow. This does work but is pretty clumsy/ugly
        if(!QObject::connect(this, SIGNAL(shellCommandResult(QString,uchar,uchar,uchar,QByteArray)), caller,   SLOT(shellCommandResult(QString,uchar,uchar,uchar,QByteArray)), Qt::UniqueConnection))
            QObject::connect(this, SIGNAL(shellCommandResult(QString,uchar,uchar,uchar,QByteArray)), caller, SIGNAL(shellCommandResult(QString,uchar,uchar,uchar,QByteArray)), Qt::UniqueConnection);

        if(!QObject::connect(this, SIGNAL(readResult(QString,uchar,uchar,uchar,QByteArray)), caller,   SLOT(readResult(QString,uchar,uchar,uchar,QByteArray)), Qt::UniqueConnection))
            QObject::connect(this, SIGNAL(readResult(QString,uchar,uchar,uchar,QByteArray)), caller, SIGNAL(readResult(QString,uchar,uchar,uchar,QByteArray)), Qt::UniqueConnection);

        if(!QObject::connect(this, SIGNAL(writeResult(QString,uchar,uchar,ALP::FileError)), caller,   SLOT(writeResult(QString,uchar,uchar,ALP::FileError)), Qt::UniqueConnection))
            QObject::connect(this, SIGNAL(writeResult(QString,uchar,uchar,ALP::FileError)), caller, SIGNAL(writeResult(QString,uchar,uchar,ALP::FileError)), Qt::UniqueConnection);

        if(!QObject::connect(this, SIGNAL(inventoryResult(QMap<QString,quint8>)), caller,   SLOT(inventoryResult(QMap<QString,quint8>)), Qt::UniqueConnection))
            QObject::connect(this, SIGNAL(inventoryResult(QMap<QString,quint8>)), caller, SIGNAL(inventoryResult(QMap<QString,quint8>)), Qt::UniqueConnection);

        if(!QObject::connect(this, SIGNAL(messageSent(bool)), caller,   SLOT(messageSent(bool)), Qt::UniqueConnection))
            QObject::connect(this, SIGNAL(messageSent(bool)), caller, SIGNAL(messageSent(bool)), Qt::UniqueConnection);

        if(!QObject::connect(this, SIGNAL(error(Client::ErrorCode)), caller, SLOT(error(Client::ErrorCode)), Qt::UniqueConnection))
            QObject::connect(this, SIGNAL(error(Client::ErrorCode)), caller, SIGNAL(error(Client::ErrorCode)), Qt::UniqueConnection);
    }

    void inventoryCallback(QMap<QString, quint8> &tags)
    {
        emit inventoryResult(tags);
    }

    void readCallback(QString tagID, quint8 rssi, quint8 fileID, quint8 offset, const QByteArray& data)
    {
        emit readResult(tagID, rssi, fileID, offset, data);
    }

    void writeCallback(QString tagID, quint8 rssi, quint8 id, ALP::FileError errorValue)
    {
        emit writeResult(tagID, rssi, id, errorValue);
    }

    void shellCommandCallback(QString tagID, quint8 rssi, quint8 sourcePort, quint8 destinationPort, const QByteArray& data)
    {
        emit shellCommandResult(tagID, rssi, sourcePort, destinationPort, data);
    }

    void messageSentCallback(bool status)
    {
        emit messageSent(status);
    }

    void errorCallback(Client::ErrorCode errorCode)
    {
        emit error(errorCode);
    }

    JobType               m_type;
    JobState              m_state;
    QQueue<MPipeMessage*> m_commMessages;
    quint32               m_jobNumber;
    int                   m_timeout;
    bool                  m_waitForRadioResponse;
    int                   m_jobTryCounter;

signals:
    /// These are used to send "job" results back to the caller
    void inventoryResult(QMap<QString, quint8> tags);
    void readResult(QString tagID, uchar rssi, uchar fileID, uchar offset, const QByteArray& data);
    void writeResult(QString tagID, uchar rssi, uchar id, ALP::FileError errorValue);
    void shellCommandResult(QString tagID, uchar rssi, uchar sourcePort, uchar destinationPort, const QByteArray& data);
    /// This callback is mainly used for broadcast messages where we don't get response message(s) at all
    void messageSent(bool status);
    void error(Client::ErrorCode);
};

/// This is a horrible monster of a class that handles the creation and running of the Job objects defined above
/// It automatically sends the all the MPipe messages in a Job and waits for responses to them.
/// It also sends any possible response messages received from end devices
class BasicCommunication : public QObject
{
    Q_OBJECT
    Q_PROPERTY(quint16 synctrainLength READ synctrainLength WRITE setSynctrainLength)
    Q_PROPERTY(quint8 channelID READ channelID WRITE setChannelID)
    Q_PROPERTY(quint8 subnet READ subnet WRITE setSubnet)
    Q_PROPERTY(quint8 subnetMask READ subnetMask WRITE setSubnetMask)
    Q_PROPERTY(quint16 clientResponseTimeout READ clientResponseTimeout WRITE setClientResponseTimeout)
    Q_PROPERTY(quint16 dialogResponseTimeout READ dialogResponseTimeout WRITE setDialogResponseTimeout)
    Q_PROPERTY(quint16 sessionTimeout READ sessionTimeout WRITE setSessionTimeout)
    Q_PROPERTY(quint8 frameControlFlags READ frameControlFlags WRITE setFrameControlFlags)
    Q_PROPERTY(quint8 frameControlFlagMask READ frameControlFlagMask WRITE setFrameControlFlagMask)
    Q_PROPERTY(QByteArray dllsHeader READ dllsHeader WRITE setDllsHeader)
    /// @todo local/global query template parameters?

public:
    explicit BasicCommunication(QObject *parent = 0);
    ~BasicCommunication();

    /// Property functions
    inline quint16 synctrainLength() const { return m_syncTrainLength; }
    inline void setSynctrainLength(const quint16 length) { m_syncTrainLength = length; }
    inline quint8 channelID() const { return m_channelID; }
    inline void setChannelID(const quint16 channel) { m_channelID = channel; }
    inline quint8 subnet() const { return m_subnet; }
    inline void setSubnet(const quint8 subnet) { m_subnet = subnet; }
    inline quint8 subnetMask() const { return m_subnetMask; }
    inline void setSubnetMask(const quint8 subnetMask) { m_subnetMask = subnetMask; }
    inline quint16 clientResponseTimeout() const { return m_clientResponseTimeout; }
    inline void setClientResponseTimeout(const quint16 timeout) { m_clientResponseTimeout = timeout; }
    inline quint16 dialogResponseTimeout() const { return m_dialogResponseTimeout; }
    inline void setDialogResponseTimeout(const quint16 timeout) { m_dialogResponseTimeout = timeout; }
    inline quint16 sessionTimeout() { return m_sessionTimeout; }
    inline void setSessionTimeout(const quint16 timeout) { m_sessionTimeout = timeout; }
    inline quint8 frameControlFlags() const { return m_frameControlFlags; }
    inline void setFrameControlFlags(quint8 flags) { m_frameControlFlags = flags; }
    inline quint8 frameControlFlagMask() const { return m_frameControlFlagMask; }
    inline void setFrameControlFlagMask(quint8 flagMask) { m_frameControlFlagMask = flagMask; }
    inline void setDllsHeader(const QByteArray &dllsHeader){ m_dllsHeader = dllsHeader; }
    inline const QByteArray &dllsHeader() { return m_dllsHeader; }
    inline int maxJobRetryCount() const { return m_maxJobRetryCount; }
    inline void setMaxJobRetryCount(int retryCount) { m_maxJobRetryCount = retryCount; }

signals:
    /// Relays messages to the Controller @todo Add some variable that explains why this message was relayed to the Controller
    void messageToController(const MPipeMessage& message);

    /// These are used to reserve and release the mpipe for the duration of the communication
    void reserveMPipe(const QObject* sender, int timeout, bool& reserved);
    void releaseMPipe(const QObject* commObj);

    void sendMessage(const QObject* sender, MPipeMessage& msg);

    /// Used to start the state machine (does nothing if it's already running)
    void startStateMachine(bool start);

    /// @todo Add error code
    void error();

    void logEvent(Client::EventType eventType, const QString &message, const QString &details);
    /// UI Signals
    void rawOutput(const QString &output) const;

public slots:
    /** These slots are called by the subscriber (straight by DisplayDevice or DASH7Endpoint or through the DBUS by the Controller)
      * Each of them first connects the callbacks and then creates a new Job object and inserts the necessary mpipe messages in the job's message queue
      * The Job is then inserted in the pending jobs queue and the state machine is triggered
      * @todo Add a possibility to not connect the callbacks and not wait for a response message (mainly for End Packet shell commands)
      */
    void shellCommand(QObject *caller, const quint64 tagID, const quint8 sourcePort, const quint8 destinationPort, const QByteArray &shellData, const bool flood, const bool waitForRadioResponse);
    /// This is a special case used (atm.) only when uploading image data. It sends only one ALP message that contains data from several ALP messages decreasing MPipe overhead.
    void unicastFastShellCommand(QObject *caller, const quint64 tagID, const quint8 sourcePort, const quint8 destinationPort, const QByteArray &shellData, const bool flood, const bool waitForRadioResponse = true);
    void unicastFastShellCommand(QObject *caller, const QString &tagID, const quint8 sourcePort, const quint8 destinationPort, const QByteArray &shellData, const bool flood, const bool waitForRadioResponse = true);
    void broadcastFastShellCommand(QObject *caller, const quint8 sourcePort, const quint8 destinationPort, const QByteArray &shellData, const bool flood, const bool waitForRadioResponse);
    void read(QObject *caller, const quint64 tagID, const quint8 readFileID, const ALP::FileBlock readFileBlock, const quint16 readOffset, const quint16 readLength, const quint8 compFileID, const ALP::FileBlock compFileBlock, const quint16 compOffset, const bool flood);
    void anycastRead(QObject *caller, const quint8 readFileID, const ALP::FileBlock readFileBlock, const quint16 readOffset, const quint16 readLength, const quint8 compFileID, const ALP::FileBlock compFileBlock, const quint16 compOffset, const QueryAPI::CAType caType, const bool noCSMAFlag, const bool noRadioResponseFlag,
                     const QueryAPI::ComparisonType compType, const QueryAPI::ComparisonParameters compParams, const QByteArray &compData, const bool flood, const bool waitForRadioResponse);
    void broadcastRead(QObject *caller, const quint8 readFileID, const ALP::FileBlock readFileBlock, const quint16 readOffset, const quint16 readLength,
                       const quint8 compFileID, const ALP::FileBlock compFileBlock, const quint16 compOffset,
                       const QueryAPI::CAType caType, const bool noCSMAFlag, const bool noRadioResponseFlag, const bool flood, const bool waitForRadioResponse);
    void write(QObject *caller, const quint64 tagID, const quint8 fileID, const ALP::FileBlock fb, const quint16 offset, const QByteArray &data, const bool flood);
    void write(QObject *caller, const quint64 tagID, const quint8 fileID, const ALP::FileBlock fb, const quint16 offset, const QByteArray &data, const QueryAPI::CAType caType, const bool noCSMA, const bool noRadioResponse, const bool flood);
    void inventory(QObject *caller, const bool flood, const quint8 compareFileID, const quint16 compareOffset, const int timeout);

    /// These functions allow the user (Controller) to build a job with "custom" messages
    /// Creates an empty Job to the queue and returns it job number
    uint addJob(QObject *caller, Job::JobType, bool waitForRadioResponse);
    /// Deletes an unfinished job @todo Should this work on running jobs as well?
    bool removeJob(quint32 jobNumber);
    /// Adds a message into a Job's message queue
    bool addMessageToJob(quint32 jobNumber, MPipeMessage *message);
    /// Marks the Job as ready to be run
    bool runJob(quint32 jobNumber);
    /// Returns the number of pending jobs
    int pendingJobCount() const;

    /// Clears the Job queue
    /// @warning This might screw up your program!
    void flushJobQueue();

private slots:
    /// This slot is called when a response message is received and it in turn calls the stateMachine slot that parses the message
    void messageHandler(const MPipeMessage& msg);
    /// The stateMachine slot sends the messages from the pending Job's message queue and
    /// parses all the response messages that are sent back by the DASH7 server
    void stateMachine(bool start, const MPipeMessage* msg = 0);
    /// All error situations (communication timeouts) reported by the DASH7Client class are handled in this slot
    void errorHandler(Client::ErrorCode);
    /// This slot is run when the inventory timer times out
    void inventoryTimeout();

private:
    enum State
    {
        checkCallReasonState,
        parseReceivedMessageState,
        sendPendingMessageState
    };

    void newRequest(Job *job, quint64 tagID, SystemAPI::Addressing adressing, QueryAPI::CommandType cmdType, QueryAPI::Opcode opcode);
    void newRequest(Job *job, quint64 tagID, SystemAPI::Addressing adressing, QueryAPI::CommandType cmdType, QueryAPI::Opcode opcode,
                    QueryAPI::CAType catype, bool noCSMA, bool noRadioResponse);
    void finishRequest(Job *job, bool flood);

    /// D7 parameters
    quint16                 m_syncTrainLength;          /// Length of the "synctrain" or flood in tics
    quint8                  m_channelID;                /// Radio channel ID
    quint8                  m_subnet;                   /// Radio subnet
    quint8                  m_subnetMask;               /// Radio subnet mask
    quint8                  m_frameControlFlags;        /// Session network frame flags
    quint8                  m_frameControlFlagMask;     /// Session network frame flag mask
    QByteArray              m_dllsHeader;               /// DLLS frame header (or something...)
    quint16                 m_clientResponseTimeout;    /// The time that the Client software waits for a response to a sent message in msecs
    quint16                 m_sessionTimeout;           /// Radio session timeout in tics
    quint16                 m_dialogResponseTimeout;    /// Radio dialog response timeout in tics


    QQueue<Job*>            m_pendingJobs;              /// A queue of pending jobs
    bool                    m_stateMachineRunning;      /// Used to check if a new job can be started or is there another job currently running
    QMap<QString, quint8>   m_tempInventoryList;        /// Used to temporarily store inventory results
    QMap<quint32, Job*>     m_unfinishedJobs;           /// Jobs that are not ready to run yet. Used with the custom job interface.
    QTimer                  m_inventoryTimer;           /// When this timer times out a inventory job is considered done and the contents of the m_tempInventoryList are sent to the job's caller (Controller)
    quint32                 m_jobNumber;                /// A running job number. Used with the custom job interface.
#ifdef Q_OS_UNIX
    timespec                m_stateMachineStarted;      /// Contains the time when the state machine was started, used as a backup to stop stateMachine if the DASH7Client timer fails
#endif
    int                     m_maxJobRetryCount;         /// Determines how many times a job/message should be retried before aborting
    /// @todo There should be a boolean variable for enabling/disabling the ALP respond bit
};

#endif // COMMUNICATION_H
