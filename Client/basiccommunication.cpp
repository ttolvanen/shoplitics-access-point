#include "basiccommunication.h"

//#define TIMEOUT 5000

BasicCommunication::BasicCommunication(QObject *parent) :
    QObject(parent)
{
    m_channelID             = 0x1E;
    m_sessionTimeout        = 220;
    m_dialogResponseTimeout = 200;
    m_subnet                = 0xFF;
    m_subnetMask            = 0xFF;
    m_frameControlFlags     = 0x00;
    m_frameControlFlagMask  = 0x00;
    m_dllsHeader.append((char)0);
//    m_dlls                  = 0x00;
    m_syncTrainLength       = 100;
    m_clientResponseTimeout = m_sessionTimeout + m_syncTrainLength + 10;
    m_jobNumber             = 0;
    m_stateMachineRunning   = false;
#ifdef Q_OS_UNIX
    m_stateMachineStarted.tv_nsec = 0;
    m_stateMachineStarted.tv_sec  = 0;
#endif
    m_maxJobRetryCount      = 2;
    m_inventoryTimer.setSingleShot(true);
    QObject::connect(&m_inventoryTimer, SIGNAL(timeout()), this, SLOT(inventoryTimeout()));
    QObject::connect(this, SIGNAL(startStateMachine(bool)), this, SLOT(stateMachine(bool))/*, Qt::QueuedConnection*/);
}

BasicCommunication::~BasicCommunication()
{
}

void BasicCommunication::shellCommand(QObject *caller, const quint64 tagID, const quint8 sourcePort, const quint8 destinationPort, const QByteArray &shellData, const bool flood, const bool waitForRadioResponse)
{
    Job *job = new Job(m_jobNumber++, Job::unicastShellcommandJob, m_clientResponseTimeout, waitForRadioResponse);
    /// 1. Connect callback signals
    job->connectCallbacks(caller);

    /// 2. Add new session & request messages to queue
    if(waitForRadioResponse)
    {
        newRequest(job, tagID, SystemAPI::UNICAST, QueryAPI::CmdType_NA2PRequest, QueryAPI::Opcode_ApplicationShell);
    }
    else
    {
        /// "No response" bit must be set
        newRequest(job, tagID, SystemAPI::UNICAST, QueryAPI::CmdType_NA2PRequest, QueryAPI::Opcode_ApplicationShell, QueryAPI::CAType_RAIND, true, true);
    }

    /// 3. Add ALP messages unique for this job to the queue
    /// Application shell
    job->m_commMessages.append(new MPipe_Query_PutShell(true));
    ((MPipe_Query_PutShell*)job->m_commMessages.last())->setShellData(sourcePort, destinationPort, shellData);

    /// 4. Add close and send messages to queue
    finishRequest(job, flood);

    job->m_state = Job::pending;
    m_pendingJobs.append(job);
    emit startStateMachine(true);
}

void BasicCommunication::unicastFastShellCommand(QObject *caller, const quint64 tagID, const quint8 sourcePort, const quint8 destinationPort, const QByteArray &shellData, const bool flood, const bool waitForRadioResponse)
{
    Job *job = new Job(m_jobNumber++, Job::unicastShellcommandJob, m_clientResponseTimeout, waitForRadioResponse);
    job->connectCallbacks(caller);

    job->m_commMessages.append(new MPipe_Agaidi_SendDataMessage(true));
    ((MPipe_Agaidi_SendDataMessage*)job->m_commMessages.last())->setUnicastData(m_channelID, m_subnet, m_subnetMask, m_frameControlFlags, m_frameControlFlagMask, m_sessionTimeout, m_dllsHeader, tagID, m_dialogResponseTimeout,
                       QByteArray(), sourcePort, destinationPort, shellData);

    if(flood)
    {
        job->m_commMessages.append(new MPipe_System_StartFlood(m_syncTrainLength, false));
    }
    else
    {
        job->m_commMessages.append(new MPipe_System_StartDialog(false));
    }

    job->m_state = Job::pending;
    m_pendingJobs.append(job);
    emit startStateMachine(true);
}

void BasicCommunication::unicastFastShellCommand(QObject *caller, const QString &tagID, const quint8 sourcePort, const quint8 destinationPort, const QByteArray &shellData, const bool flood, const bool waitForRadioResponse)
{
    Job *job = new Job(m_jobNumber++, Job::unicastShellcommandJob, m_clientResponseTimeout, waitForRadioResponse);
    job->connectCallbacks(caller);

    QByteArray respChanList;
    job->m_commMessages.append(new MPipe_Agaidi_SendDataMessage(true));
    ((MPipe_Agaidi_SendDataMessage*)job->m_commMessages.last())->setUnicastData(m_channelID, m_subnet, m_subnetMask, m_frameControlFlags, m_frameControlFlagMask, m_sessionTimeout, m_dllsHeader, tagID, m_dialogResponseTimeout,
                       respChanList, sourcePort, destinationPort, shellData);

    if(flood)
    {
        job->m_commMessages.append(new MPipe_System_StartFlood(m_syncTrainLength, false));
    }
    else
    {
        job->m_commMessages.append(new MPipe_System_StartDialog(false));
    }

    job->m_state = Job::pending;
    m_pendingJobs.append(job);
    emit startStateMachine(true);
}

void BasicCommunication::broadcastFastShellCommand(QObject *caller, const quint8 sourcePort, const quint8 destinationPort, const QByteArray &shellData, const bool flood, const bool waitForRadioResponse)
{
    Job *job = new Job(m_jobNumber++, Job::broadcastShellcommandJob, m_clientResponseTimeout, waitForRadioResponse);
    job->connectCallbacks(caller);

    job->m_commMessages.append(new MPipe_Agaidi_SendDataMessage(true));

    ((MPipe_Agaidi_SendDataMessage*)job->m_commMessages.last())->setBroadcastData(m_channelID, m_subnet, m_subnetMask, m_frameControlFlags, m_frameControlFlagMask, m_sessionTimeout, m_dllsHeader,
                                                                                   m_dialogResponseTimeout, QByteArray(), sourcePort, destinationPort, shellData);

    if(flood)
    {
        job->m_commMessages.append(new MPipe_System_StartFlood(m_syncTrainLength, false));
    }
    else
    {
        job->m_commMessages.append(new MPipe_System_StartDialog(false));
    }

    job->m_state = Job::pending;
    m_pendingJobs.append(job);
    emit startStateMachine(true);
}

void BasicCommunication::read(QObject *caller, const quint64 tagID, const quint8 readFileID, const ALP::FileBlock readFileBlock, const quint16 readOffset, const quint16 readLength,
                              const quint8 compFileID, const ALP::FileBlock compFileBlock, const quint16 compOffset, const bool flood)
{
    Job *job = new Job(m_jobNumber++, Job::readJob, m_clientResponseTimeout);
    /// 1. Connect callback signal
    job->connectCallbacks(caller);

    /// 2. Build new session & request
    newRequest(job, tagID, SystemAPI::UNICAST, QueryAPI::CmdType_A2PInitialRequest, QueryAPI::Opcode_FileFileCollection);

    /// 3. ALP messages unique for this job
    /// ISF comparison template
    /// Compare UID
    bool series;
    if(compFileBlock == ALP::ISFSB) series = true;
    else                            series = false;
    job->m_commMessages.append(new MPipe_Query_PutISFComp(true));
    ((MPipe_Query_PutISFComp*)job->m_commMessages.last())->setCompareData(series, compFileID, compOffset);
    /// ISF call template
    if(readFileBlock == ALP::ISFSB) series = true;
    else                            series = false;
    job->m_commMessages.append(new MPipe_Query_PutISFCall(true));
    ((MPipe_Query_PutISFCall*)job->m_commMessages.last())->setCallData(series, readFileID, readLength, readOffset);


    /// 4. Close and send
    finishRequest(job, flood);
    job->m_state = Job::pending;
    m_pendingJobs.enqueue(job);
    emit startStateMachine(true);
}

void BasicCommunication::anycastRead(QObject *caller, const quint8 readFileID, const ALP::FileBlock readFileBlock, const quint16 readOffset, const quint16 readLength,
                                     const quint8 compFileID, const ALP::FileBlock compFileBlock, const quint16 compOffset,
                                     const QueryAPI::CAType caType, const bool noCSMAFlag, const bool noRadioResponseFlag,
                                     const QueryAPI::ComparisonType compType, const QueryAPI::ComparisonParameters compParams, const QByteArray &compData, const bool flood,
                                     const bool waitForRadioResponse)
{
    Job *job = new Job(m_jobNumber++, Job::readJob, m_clientResponseTimeout, waitForRadioResponse);
    /// 1. Connect callback signal
    job->connectCallbacks(caller);

    /// 2. Build new session & request
    newRequest(job, 0, SystemAPI::ANYCAST, QueryAPI::CmdType_NA2PRequest, QueryAPI::Opcode_FileFileCollection, caType, noCSMAFlag, noRadioResponseFlag);

    /// 3. ALP messages unique for this job
    /// Query template for Anycast
    job->m_commMessages.append(new MPipe_Query_PutQuery(true));
    ((MPipe_Query_PutQuery*)job->m_commMessages.last())->setQueryData(compType, compParams, compData);

    /// ISF comparison template
    /// Compare UID
    bool series;
    if(compFileBlock == ALP::ISFSB) series = true;
    else                            series = false;
    job->m_commMessages.append(new MPipe_Query_PutISFComp(true));
    ((MPipe_Query_PutISFComp*)job->m_commMessages.last())->setCompareData(series, compFileID, compOffset);
    /// ISF call template
    if(readFileBlock == ALP::ISFSB) series = true;
    else                            series = false;
    job->m_commMessages.append(new MPipe_Query_PutISFCall(true));
    ((MPipe_Query_PutISFCall*)job->m_commMessages.last())->setCallData(series, readFileID, readLength, readOffset);


    /// 4. Close and send
    finishRequest(job, flood);
    job->m_state = Job::pending;
    m_pendingJobs.enqueue(job);
    emit startStateMachine(true);
}

void BasicCommunication::broadcastRead(QObject *caller, const quint8 readFileID, const ALP::FileBlock readFileBlock, const quint16 readOffset, const quint16 readLength,
                                       const quint8 compFileID, const ALP::FileBlock compFileBlock, const quint16 compOffset,
                                       const QueryAPI::CAType caType, const bool noCSMAFlag, const bool noRadioResponseFlag, const bool flood, const bool waitForRadioResponse)
{
    Job *job = new Job(m_jobNumber++, Job::readJob, m_clientResponseTimeout, waitForRadioResponse);
    /// 1. Connect callback signal
    job->connectCallbacks(caller);

    /// 2. Build new session & request
    newRequest(job, 0, SystemAPI::BROADCAST, QueryAPI::CmdType_NA2PRequest, QueryAPI::Opcode_FileFileCollection, caType, noCSMAFlag, noRadioResponseFlag);

    /// 3. ALP messages unique for this job
    /// ISF comparison template
    /// Compare UID
    bool series;
    if(compFileBlock == ALP::ISFSB) series = true;
    else                            series = false;
    job->m_commMessages.append(new MPipe_Query_PutISFComp(true));
    ((MPipe_Query_PutISFComp*)job->m_commMessages.last())->setCompareData(series, compFileID, compOffset);
    /// ISF call template
    if(readFileBlock == ALP::ISFSB) series = true;
    else                            series = false;
    job->m_commMessages.append(new MPipe_Query_PutISFCall(true));
    ((MPipe_Query_PutISFCall*)job->m_commMessages.last())->setCallData(series, readFileID, readLength, readOffset);


    /// 4. Close and send
    finishRequest(job, flood);
    job->m_state = Job::pending;
    m_pendingJobs.enqueue(job);
    emit startStateMachine(true);
}

void BasicCommunication::write(QObject *caller, const quint64 tagID, const quint8 fileID, const ALP::FileBlock fb, const quint16 offset, const QByteArray &data, const bool flood)
{
    Job *job = new Job(m_jobNumber++, Job::writeJob, m_clientResponseTimeout);
    /// 1. Connect callback signal
    job->connectCallbacks(caller);

    /// 2. Build new session & request
    newRequest(job, tagID, SystemAPI::UNICAST, QueryAPI::CmdType_A2PInitialRequest, QueryAPI::Opcode_ProposeDatastream);

    /// 3. ALP messages unique for this job
    /// Propose datastream template with ALP message
    MPipe_FileSystem_WriteData submsg(fb, true);
    submsg.appendPayloadData(fileID, offset, data);
    /// Footer bytes are unnecessary in the embedded ALP message so they are removed (footer is always the last 4 bytes in the msg)
    job->m_commMessages.append(new MPipe_Query_PutPropDs(true));
    ((MPipe_Query_PutPropDs*)job->m_commMessages.last())->setPropDsData(QByteArray(), submsg.toByteArray().left(submsg.length() - 4));

    /// 4. Close and send
    finishRequest(job, flood);
    job->m_state = Job::pending;
    m_pendingJobs.enqueue(job);
    emit startStateMachine(true);
}

void BasicCommunication::write(QObject *caller, const quint64 tagID, const quint8 fileID, const ALP::FileBlock fb, const quint16 offset,
                               const QByteArray &data, const QueryAPI::CAType caType, const bool noCSMA, const bool noRadioResponse, const bool flood)
{
    Job *job = new Job(m_jobNumber++, Job::writeJob, m_clientResponseTimeout, !noRadioResponse);
    /// 1. Connect callback signal
    job->connectCallbacks(caller);

    /// 2. Build new session & request
    newRequest(job, tagID, SystemAPI::UNICAST, QueryAPI::CmdType_A2PInitialRequest, QueryAPI::Opcode_ProposeDatastream, caType, noCSMA, noRadioResponse);

    /// 3. ALP messages unique for this job
    /// Propose datastream template with ALP message
    MPipe_FileSystem_WriteData submsg(fb, true);
    submsg.appendPayloadData(fileID, offset, data);
    /// Footer bytes are unnecessary in the embedded ALP message so they are removed (footer is always the last 4 bytes in the msg)
    job->m_commMessages.append(new MPipe_Query_PutPropDs(true));
    ((MPipe_Query_PutPropDs*)job->m_commMessages.last())->setPropDsData(QByteArray(), submsg.toByteArray().left(submsg.length() - 4));

    /// 4. Close and send
    finishRequest(job, flood);
    job->m_state = Job::pending;
    m_pendingJobs.enqueue(job);
    emit startStateMachine(true);
}

void BasicCommunication::inventory(QObject *caller, const bool flood, const quint8 compareFileID, const quint16 compareOffset, const int timeout)
{
    Job *job = new Job(m_jobNumber++, Job::inventoryJob, m_clientResponseTimeout);
    /// 1. Connect callback signal
    job->connectCallbacks(caller);

    /// 2. New session
    newRequest(job, 0, SystemAPI::BROADCAST, QueryAPI::CmdType_NA2PRequest, QueryAPI::Opcode_InvFromFile, QueryAPI::CAType_RAIND, false, false);

    /// 3. ALP messages unique for this action
    /// ISF comparison template
    job->m_commMessages.append(new MPipe_Query_PutISFComp(true));
    ((MPipe_Query_PutISFComp*)job->m_commMessages.last())->setCompareData(false, compareFileID, compareOffset);

    /// 4. Close and send
    finishRequest(job, flood);
    job->m_state = Job::pending;
    m_pendingJobs.append(job);
    /// Set inventory timeout
    m_inventoryTimer.setInterval(timeout);
    emit startStateMachine(true);
}

void BasicCommunication::newRequest(Job *job, quint64 tagID, SystemAPI::Addressing adressing, QueryAPI::CommandType cmdType, QueryAPI::Opcode opcode)
{
    /// New session
    job->m_commMessages.enqueue(new MPipe_System_NewSession(true));
    ((MPipe_System_NewSession*)job->m_commMessages.last())->setSessionData(m_channelID, m_subnet, m_subnetMask, m_frameControlFlags, m_frameControlFlagMask, m_sessionTimeout, m_dllsHeader);


    /// Open request
    switch(adressing)
    {
        case SystemAPI::BROADCAST:
        job->m_commMessages.enqueue(new MPipe_System_OpenRequest(adressing, true));
        break;

        case SystemAPI::UNICAST:
        job->m_commMessages.enqueue(new MPipe_System_OpenRequest(adressing, true));
        ((MPipe_System_OpenRequest*)job->m_commMessages.last())->setUID(tagID);
        break;

//        case SystemAPI::ANYCAST:
//        job->m_commMessages.enqueue(MPipe_System_OpenRequest(adressing, true));
//        ((MPipe_System_OpenRequest*)&job->m_commMessages.last())->setAnycastData(0, 0, QByteArray(), QByteArray()); /// @todo Make these values editable!!
//        break;

        case SystemAPI::ANYCAST:
        case SystemAPI::MULTICAST:
        default:
        qFatal("BasicCommunication: ERROR, Anycast & Multicast not yet supported!!");
        break;
    }

    /// Command template
    job->m_commMessages.enqueue(new MPipe_Query_PutCommand(true));
    ((MPipe_Query_PutCommand*)job->m_commMessages.last())->setCommandData(cmdType, opcode);

    /// Dialog template
    QByteArray temp;
    job->m_commMessages.enqueue(new MPipe_Query_PutDialog(true));
    /// Dialog timeout should be the same or less than the session timeout!
    ((MPipe_Query_PutDialog*)job->m_commMessages.last())->setDialogData(m_dialogResponseTimeout, temp);
}

void BasicCommunication::newRequest(Job *job, quint64 tagID, SystemAPI::Addressing adressing, QueryAPI::CommandType cmdType,
                                    QueryAPI::Opcode opcode, QueryAPI::CAType catype, bool noCSMA, bool noRadioResponse)
{
    /// New session
    job->m_commMessages.enqueue(new MPipe_System_NewSession(true));
    ((MPipe_System_NewSession*)job->m_commMessages.last())->setSessionData(m_channelID, m_subnet, m_subnetMask, m_frameControlFlags, m_frameControlFlagMask, m_sessionTimeout, m_dllsHeader);

    /// Open request
    switch(adressing)
    {
        case SystemAPI::BROADCAST:
        job->m_commMessages.enqueue(new MPipe_System_OpenRequest(adressing, true));
        break;

        case SystemAPI::UNICAST:
        job->m_commMessages.enqueue(new MPipe_System_OpenRequest(adressing, true));
        ((MPipe_System_OpenRequest*)job->m_commMessages.last())->setUID(tagID);
        break;

        case SystemAPI::ANYCAST:
        job->m_commMessages.enqueue(new MPipe_System_OpenRequest(adressing, true));
        ((MPipe_System_OpenRequest*)job->m_commMessages.last())->setAnycastData(0, 0, QByteArray(), QByteArray()); /// @todo Make these values editable!!
        break;

        case SystemAPI::MULTICAST:
        default:
        qFatal("BasicCommunication: ERROR, Multicast not yet supported!!");
        break;
    }

    /// Command template
    job->m_commMessages.enqueue(new MPipe_Query_PutCommand(true));
    ((MPipe_Query_PutCommand*)job->m_commMessages.last())->setCommandData(cmdType, opcode, catype, noCSMA, noRadioResponse);

    /// Dialog template
    QByteArray temp;
    job->m_commMessages.enqueue(new MPipe_Query_PutDialog(true));
    /// Dialog timeout should be the same or less than the session timeout!
    ((MPipe_Query_PutDialog*)job->m_commMessages.last())->setDialogData(m_dialogResponseTimeout, temp);
}

void BasicCommunication::finishRequest(Job *job, bool flood)
{
    /// Close request
    job->m_commMessages.enqueue(new MPipe_System_CloseRequest(true));

    /// Begin dialog
    if(flood)
    {
        job->m_commMessages.enqueue(new MPipe_System_StartFlood(m_syncTrainLength, false));
    }
    else
    {
        job->m_commMessages.enqueue(new MPipe_System_StartDialog(false/*true*/));
    }
}

uint BasicCommunication::addJob(QObject* caller, Job::JobType jobType, bool waitForRadioResponse)
{
    Job *job = new Job(m_jobNumber++, jobType, m_clientResponseTimeout, waitForRadioResponse);
    job->connectCallbacks(caller);
    m_unfinishedJobs.insert(job->m_jobNumber, job);
    return job->m_jobNumber;
}

bool BasicCommunication::removeJob(quint32 jobNumber)
{
    if(m_unfinishedJobs.contains(jobNumber))
    {
        delete m_unfinishedJobs.take(jobNumber);
        return true;
    }
    else
    {
        return false;
    }
}

bool BasicCommunication::addMessageToJob(quint32 jobNumber, MPipeMessage *message)
{
    if(m_unfinishedJobs.contains(jobNumber))
    {
        m_unfinishedJobs[jobNumber]->m_commMessages.enqueue(message);
        return true;
    }
    else
    {
        return false;
    }
}

bool BasicCommunication::runJob(quint32 jobNumber)
{
    if(m_unfinishedJobs.contains(jobNumber))
    {
        m_unfinishedJobs[jobNumber]->m_state = Job::pending;
        m_pendingJobs.append(m_unfinishedJobs.take(jobNumber));
        emit startStateMachine(true);
        return true;
    }
    else
    {
        return false;
    }
}

int BasicCommunication::pendingJobCount() const
{
    return m_pendingJobs.count();
}


void BasicCommunication::messageHandler(const MPipeMessage& msg)
{
    stateMachine(false, &msg);
}

void BasicCommunication::stateMachine(bool start, const MPipeMessage* receivedMsg)
{
    State state = checkCallReasonState;
    bool run = true;

    while(run)
    {
        switch(state)
        {
            case checkCallReasonState:
                /// Check if we are trying to start the state machine or is this a received message
                if(start)
                {
#ifdef Q_OS_UNIX
                    /// Get the current time
                    timespec currentTime;
                    /// @todo Check return value!
                    clock_gettime(CLOCK_MONOTONIC, &currentTime);
#endif
                    /// We are trying to start the state machine, check if it's already running or if it has run for long enough
                    if(m_stateMachineRunning
#ifdef Q_OS_UNIX
                       && m_stateMachineStarted.tv_sec + 15 < currentTime.tv_sec)
#else
                        )
#endif
                    {
                        /// State machine is already running, return.
                        /// The machine will automatically process the next job in the queue when the current one is done
#ifdef USE_UI
                        emit rawOutput("BasicCommunication: Could not start state machine, it's already running");
#else
                        qDebug() << "BasicCommunication: Could not start state machine, it's already running";
#endif
                        return;
                    }
                    else
                    {
                        /// Set the state machine state to running
                        m_stateMachineRunning = true;
#ifdef Q_OS_UNIX
                        /// @todo Check return value!
                        clock_gettime(CLOCK_MONOTONIC, &m_stateMachineStarted);
#endif
                        state = sendPendingMessageState;
                    }
                }
                else
                {
                    /// Received a message, parse it
                    state = parseReceivedMessageState;
                }
                break;

            case parseReceivedMessageState:
                /// Check if there are any pending jobs in the queue
                if(m_pendingJobs.isEmpty())
                {
                    /// No pending jobs, forward message to Controller
#ifdef USE_UI
                    emit rawOutput("BasicCommunication error. Received a message even though no pending jobs!");
#else
                    qDebug() << "BasicCommunication error. Received a message even though no pending jobs!";
#endif
                    emit messageToController(*receivedMsg);
                    run = false;
                }
                else
                {
                    /// Check the pending job state
                    if(m_pendingJobs.first()->m_state == Job::pending)
                    {
                        /// Check if there are any messages in the pending messages queue (there should be!)
                        if(m_pendingJobs.first()->m_commMessages.isEmpty())
                        {
                            /// @todo Report error (and send message to Controller)
#ifdef USE_UI
                            emit rawOutput("BasicCommunication error. Job state is pending, but there are no pending messages in the message queue!");
#else
                            qDebug() << "BasicCommunication error. Job state is pending, but there are no pending messages in the message queue!";
#endif
                            /// Remove job from queue (is this ok?)
                            delete m_pendingJobs.dequeue();
                            state = sendPendingMessageState;
                        }
                        else
                        {
                            /// Check if the received message is a response to the previously sent message
                            if(receivedMsg->directiveId() == m_pendingJobs.first()->m_commMessages.first()->directiveId())
                            {
                                if(receivedMsg->directiveId() == ALP::DirID_FileSystem)     /// Filesystem messages
                                {
                                    /// Error. We send these messages from this class only inside Propose datastream messages. Not by themselves
#ifdef USE_UI
                                    emit rawOutput("BasicCommunication error. Received a Filesystem API message. These messages are not used by BasicCommunication");
#else
                                    qDebug() << "BasicCommunication error. Received a Filesystem API message. These messages are not used by BasicCommunication";
#endif
                                    /// @todo Relay message to controller(?)
                                    run = false;
                                }
                                else if(receivedMsg->directiveId() == ALP::DirID_Session)    /// Session API messages
                                {
                                    if((receivedMsg->directiveCmd() & 0x3F) == m_pendingJobs.first()->m_commMessages.first()->directiveCmd())
                                    {
                                        /// Not used
#ifdef USE_UI
                                        emit rawOutput("BasicCommunication error. Received a Filesystem API message. These messages are not used by BasicCommunication");
#else
                                        qDebug() << "BasicCommunication error. Received a Session API message. These messages are not used by BasicCommunication";
#endif
                                    }
                                    run = false;
                                }
                                else if(receivedMsg->directiveId() == ALP::DirID_System)     /// System API messages
                                {
                                    if((receivedMsg->directiveCmd() & 0x3F) == m_pendingJobs.first()->m_commMessages.first()->directiveCmd())
                                    {
                                        /// Check if message was handled successfully
                                        if(static_cast<const MPipe_System_Response *>(receivedMsg)->retVal() != 0)   /// 0 == (should be) error
                                        {
                                            /// Obsolete?
                                            /// Response OK. Check if this was a response to a begin dialog/flood message.
                                            /// In which case we DON'T want to send more messages through the MPipe before a response has been received
                                            if(m_pendingJobs.first()->m_commMessages.first()->directiveCmd() == ALP::DirCMD_StartDialog ||
                                               m_pendingJobs.first()->m_commMessages.first()->directiveCmd() == ALP::DirCMD_StartFlood)
                                            {


                                                run = false;
                                                /// Set job state to waitingForResponse
                                                m_pendingJobs.first()->m_state = Job::waitingForResponse;
                                                /// Start the inventory timer if this was an inventory job
                                                if(m_pendingJobs.first()->m_type == Job::inventoryJob)
                                                {
                                                    m_inventoryTimer.start();
                                                }
                                            }
                                            else
                                            {
                                                state = sendPendingMessageState;
                                            }
                                            /// Remove the last sent message from the queue
                                            delete m_pendingJobs.first()->m_commMessages.dequeue();
                                        }
                                        else
                                        {
                                            /// Response not OK. Resend last message
#ifdef USE_UI
                                            emit rawOutput("BasicCommunication error. Received a System API message with not OK response value. Resending last message");
#else
                                            qDebug() << "BasicCommunication error. Received a System API message with not OK response value. Resending last message.";
#endif
                                            Client::SleeperThread::msleep(500);
                                            if(++(m_pendingJobs.first()->m_jobTryCounter) > m_maxJobRetryCount)
                                            {
                                                /// The job has failed too many times, delete it
#ifdef USE_UI
                                                emit rawOutput("BasicCommunication error. A Job has failed too many times, aborting");
#else
                                                qDebug() << "BasicCommunication error. A Job has failed too many times, aborting.";
#endif
                                                this->errorHandler(Client::MessageParseError);
                                            }
                                            state = sendPendingMessageState;
                                        }
                                    }
                                    else
                                    {
                                        /// Received message is not a response to the last sent msg
#ifdef USE_UI
                                        emit rawOutput("BasicCommunication error. Received message is not a response to the last sent System API message");
#else
                                        qDebug() << "BasicCommunication error. Received message is not a response to the last sent System API message.";
#endif
                                        /// Relay received message to Controller
                                        emit messageToController(*receivedMsg);
                                        run = false;
                                    }
                                }
                                else if(receivedMsg->directiveId() == ALP::DirID_Query)      /// Query API messages
                                {
                                    /// Mask the response bit (0x40) out
                                    if((receivedMsg->directiveCmd() & 0x3F) == m_pendingJobs.first()->m_commMessages.first()->directiveCmd())
                                    {
                                        /// Check if message was handled successfully
                                        if(static_cast<const MPipe_Query_Response *>(receivedMsg)->status() != 0)   /// 0 == error
                                        {
                                            /// Response OK. Remove the last sent message from the queue and change state to send pending message
                                            delete m_pendingJobs.first()->m_commMessages.dequeue();
                                            state = sendPendingMessageState;
                                        }
                                        else
                                        {
                                            /// Response not OK. Resend last message
#ifdef USE_UI
                                            emit rawOutput("BasicCommunication error. Received a Query API message with not OK response value. Resending last message.");
#else
                                            qDebug() << "BasicCommunication error. Received a Query API message with not OK response value. Resending last message.";
#endif
                                            Client::SleeperThread::msleep(500);
                                            if(++(m_pendingJobs.first()->m_jobTryCounter) > m_maxJobRetryCount)
                                            {
                                                /// The job has failed too many times, delete it
#ifdef USE_UI
                                                emit rawOutput("BasicCommunication error. A Job has failed too many times, aborting.");
#else
                                                qDebug() << "BasicCommunication error. A Job has failed too many times, aborting.";
#endif
                                                this->errorHandler(Client::MessageParseError);
                                            }
                                            else
                                            {
                                                state = sendPendingMessageState;
                                            }
                                            state = sendPendingMessageState;
                                        }
                                    }
                                    else
                                    {
                                        /// Received message is not a response to the last sent msg
#ifdef USE_UI
                                        emit rawOutput("BasicCommunication error. Received message is not a response to the last sent Query API message.");
#else
                                        qDebug() << "BasicCommunication error. Received message is not a response to the last sent Query API message.";
#endif
                                        /// Relay received message to Controller
                                        emit messageToController(*receivedMsg);
                                        run = false;
                                    }
                                }
                                else if(receivedMsg->directiveId() == ALP::DirID_Agaidi)    /// Agaidi API messages
                                {
                                    /// Mask the response bit (0x40) out
                                    if((receivedMsg->directiveCmd() & 0x3F) == m_pendingJobs.first()->m_commMessages.first()->directiveCmd())
                                    {
                                        /// @todo Actually check the status
                                        /// Response OK. Remove the last sent message from the queue and change state to send pending message
                                        delete m_pendingJobs.first()->m_commMessages.dequeue();
                                        state = sendPendingMessageState;
                                    }
                                    /// A response message to the "send data" message is not sent anymore, instead we should wait for a "TX done" msg
//                                    else if(m_pendingJobs.first()->m_commMessages.first().DirectiveCMD() == ALP::DirCMD_SendData &&
//                                            (receivedMsg->DirectiveCMD() & 0x3F) == ALP::DirCMD_TXDone)
//                                    {
//                                        /// Response OK. Remove the last sent message from the queue and change state to send pending message
//                                        m_pendingJobs.first()->m_commMessages.dequeue();
//                                        state = sendPendingMessageState;
//                                    }
                                    else
                                    {
#ifdef USE_UI
                                        emit rawOutput("BasicCommunication error. An incorrect/unknown Agaidi API message received(?)");
#else
                                        qDebug() << "Error. An incorrect/unknown Agaidi API message received(?)";
#endif
                                        emit messageToController(*receivedMsg);
                                        run = false;
                                    }
                                }
                                else if(receivedMsg->directiveId() == ALP::DirID_Response)  /// Response API messages
                                {
                                    /// @note The program should never enter this branch because we check if the DirIDs
                                    /// match and because we NEVER send response messages the above if should never be true

                                    /// Response received when a job was pending
                                    /// This was probably a response to some previous job that has timed out(?)
#ifdef USE_UI
                                    emit rawOutput("BasicCommunication error. A Response API message received when a job was still pending");
#else
                                    qDebug() << "BasicCommunication error. A Response API message received when a job was still pending";
#endif
                                    emit messageToController(*receivedMsg);
                                    run = false;
                                }
                            }
                            else
                            {
                                /// Received message is not a response to the last sent msg
#ifdef USE_UI
                                emit rawOutput("BasicCommunication error. Received message is not a response to the last sent message. DirIDs don't match.");
#else
                                qDebug() << "BasicCommunication error. Received message is not a response to the last sent message. DirIDs don't match.";
#endif
                                /// Relay received message to Controller
                                emit messageToController(*receivedMsg);
                                run = false;
                            }
                        }
                    }
                    else if(m_pendingJobs.first()->m_state == Job::waitingForResponse)
                    {
                        if(receivedMsg->directiveId() == ALP::DirID_Response)   /// Response API messages
                        {
                            /// Get tag data from the message
                            QString id  = static_cast<const MPipe_Response_Message *>(receivedMsg)->getSenderId();
                            quint8 rssi = static_cast<const MPipe_Response_Message *>(receivedMsg)->getRSSI();

                            if(receivedMsg->directiveCmd() == ALP::DirCMD_ISFQueryResponse &&
                                    m_pendingJobs.first()->m_type == Job::readJob)
                            {
                                /// Log RSSI & ID
//                                emit logEvent("BasicCommunication: ISF query response message received from tag ID: "
//                                              + ((MPipe_Response_Message*)receivedMsg)->getSenderID()
//                                              + " RSSI: " + QString::number(((MPipe_Response_Message*)receivedMsg)->getRSSI()));

                                /// Get read data from the message
//                                quint64 id  = ((MPipe_Response_ISFQuery*)receivedMsg)->getID();
//                                quint8 rssi = ((MPipe_Response_ISFQuery*)receivedMsg)->getRSSI();
                                quint8 fileID;
                                quint8 offset;
                                QByteArray data;
                                if(static_cast<const MPipe_Response_ISFQuery *>(receivedMsg)->getPayloadData(fileID, offset, data))
                                {
                                    /// The response message contained a proper read response, send data back to controller
                                    emit releaseMPipe(this);
                                    m_pendingJobs.first()->readCallback(id, rssi, fileID, offset, data);
                                    /// Check if there are any messages in the queue (shouldn't be!)
                                    if(m_pendingJobs.first()->m_commMessages.isEmpty())
                                    {
                                        /// Job done, remove it from the queue
                                        delete m_pendingJobs.dequeue();
                                    }
                                    else
                                    {
                                        /// There shouldn't be any messages in the queue anymore :/
#ifdef USE_UI
                                        emit rawOutput("BasicCommunication error. Done job still has messages in it's queue!");
#else
                                        qDebug() << "Error. Done job still has messages in it's queue!";
#endif
                                    }
                                    state = sendPendingMessageState;
                                }
                                else
                                {
                                    /// Response corrupt
#ifdef USE_UI
                                    emit rawOutput("BasicCommunication error. Received ISF Query reponse corrupted.");
#else
                                    qDebug() << "BasicCommunication error. Received ISF Query reponse corrupted.";
#endif
                                    m_pendingJobs.first()->errorCallback(Client::MessageParseError);
                                    /// Job done! Remove it from the queue
                                    delete m_pendingJobs.dequeue();
                                    state = sendPendingMessageState;
                                    emit releaseMPipe(this);
                                }
                            }
                            else if(receivedMsg->directiveCmd() == ALP::DirCMD_DatastreamResponse && m_pendingJobs.first()->m_type == Job::writeJob)
                            {
//                                emit logEvent("BasicCommunication: Datastream response message received from tag ID: "
//                                              + ((MPipe_Response_Message*)receivedMsg)->getSenderID()
//                                              + " RSSI: " + QString::number(((MPipe_Response_Message*)receivedMsg)->getRSSI()));

                                /// Get the embedded response message
                                MPipeMessage *embeddedMsg = static_cast<const MPipe_Response_Datastream *>(receivedMsg)->getResponseALP();
                                /// Check if we got a correct response
                                /// @todo Check the file block also
                                switch(embeddedMsg->directiveCmd() & 0x0F)  /// Compare only the operand part of the opcode/DirCMD
                                {
                                    /// File error is the response to write messages. If all is OK then error value is "no error"
                                    case ALP::DirCMD_FileError:
                                        quint8 fileid;
                                        ALP::FileError errorValue;

                                        if(static_cast<MPipe_FileSystem_Error *>(embeddedMsg)->popPayloadData(fileid, errorValue))
                                        {
                                            /// Release MPipe and send response result to controller
                                            emit releaseMPipe(this);
                                            /// Don't check the job type, reads are done with ISF Queries not ALPs embedded in Datastream messages
                                            /// (Also the job type is already checked above...)
//                                            /// Check if this is a response to a write operation
//                                            if(((Job)m_pendingJobs.first()).type == Job::writeJob)
//                                            {
                                                m_pendingJobs.first()->writeCallback(id, rssi, fileid, errorValue);
//                                            }
//                                            else if(((Job)m_pendingJobs.first()).type == Job::readJob)
//                                            {
//                                                /// Read error
//                                                /// @todo Send error value to controller
//                                            }
//                                            else
//                                            {
//                                                qDebug() << "Error. Unexpected message received";
//                                            }
                                            /// Response OK. Remove the done job from the job queue and change state to send pending message
                                            delete m_pendingJobs.dequeue();
                                            state = sendPendingMessageState;
                                        }
                                        else
                                        {
                                            /// Response corrupt
#ifdef USE_UI
                                            emit rawOutput("BasicCommunication error. Received ISF write reponse corrupted.");
#else
                                            qDebug() << "BasicCommunication error. Received ISF write reponse corrupted.";
#endif
                                            m_pendingJobs.first()->errorCallback(Client::MessageParseError);
                                            /// Job done! Remove it from the queue
                                            delete m_pendingJobs.dequeue();
                                            state = sendPendingMessageState;
                                            emit releaseMPipe(this);
                                        }
                                        break;

    /**                             /// This class shouldn't receive these messages
                                    case ALP::DirCMD_ReturnFilePerms:
                                        if((m_commMessages.first().DirectiveCMD() & 0x0F) == ALP::DirCMD_ReadFilePerms)
                                        {
                //                            m_commMutex->unlock();
                                            /// @todo This check should be protected with a mutex...
                                            if(m_commSemaphore->available() == 0) m_commSemaphore->release(1);
                                            emit releaseMPipe(this);
                                        }
                                        break;

                                    case ALP::DirCMD_ReturnFileData:
                                        if((m_commMessages.first().DirectiveCMD() & 0x0F) == ALP::DirCMD_ReadFileData)
                                        {
                //                            m_commMutex->unlock();
                                            /// @todo This check should be protected with a mutex...
                                            if(m_commSemaphore->available() == 0) m_commSemaphore->release(1);
                                            emit releaseMPipe(this);
                                            emit writeResult(true);
                                        }
                                        break;

                                    case ALP::DirCMD_ReturnFileHeader:
                                        if((m_commMessages.first().DirectiveCMD() & 0x0F) == ALP::DirCMD_ReadFileHeader)
                                        {
                //                            m_commMutex->unlock();
                                            /// @todo This check should be protected with a mutex...
                                            if(m_commSemaphore->available() == 0) m_commSemaphore->release(1);
                                            emit releaseMPipe(this);
                                            emit writeResult(true);
                                        }
                                        break;

                                    case ALP::DirCMD_ReturnFileHeaderAndData:
                                        if((m_commMessages.first().DirectiveCMD() & 0x0F) == ALP::DirCMD_ReadFileHeaderAndData)
                                        {
                //                            m_commMutex->unlock();
                                            /// @todo This check should be protected with a mutex...
                                            if(m_commSemaphore->available() == 0) m_commSemaphore->release(1);
                                            emit releaseMPipe(this);
                                            emit writeResult(true);
                                        }
                                        break;
    */
                                    default:
                                        emit messageToController(*receivedMsg);
                                        run = false;
#ifdef USE_UI
                                        emit rawOutput("BasicCommunication error. Unknown message received");
#else
                                        qDebug() << "BasicCommunication error. Unknown message received";
#endif
                                        break;
                                }
                                /// Delete the "embedded" ALP message
                                delete embeddedMsg;
                            }
                            else if(receivedMsg->directiveCmd() == ALP::DirCMD_InventoryResponse && m_pendingJobs.first()->m_type == Job::inventoryJob)
                            {
//                                emit logEvent("BasicCommunication: Inventory response message received from tag ID: "
//                                              + ((MPipe_Response_Message*)receivedMsg)->getSenderID()
//                                              + " RSSI: " + QString::number(((MPipe_Response_Message*)receivedMsg)->getRSSI()));

                                /// Put tag data in the temporary list
                                m_tempInventoryList.insert(static_cast<const MPipe_Response_Inventory *>(receivedMsg)->getSenderId(), static_cast<const MPipe_Response_Inventory *>(receivedMsg)->getRSSI());
                                /// Exit state machine
                                run = false;
                            }
                            else if(receivedMsg->directiveCmd() == ALP::DirCMD_ACKResponse)   /// What was this used for again?
                            {
                                run = false;
    //                            emit releaseMPipe(this);
                            }
                            else if(receivedMsg->directiveCmd() == ALP::DirCMD_ShellCommandResponse && m_pendingJobs.first()->m_type == Job::unicastShellcommandJob)
                            {
//                                emit logEvent("BasicCommunication: Shell command response message received from tag ID: "
//                                              + ((MPipe_Response_Message*)receivedMsg)->getSenderID()
//                                              + " RSSI: " + QString::number(((MPipe_Response_Message*)receivedMsg)->getRSSI()));

                                quint8 sourcePort, destPort;
                                QByteArray data;
                                if(static_cast<const MPipe_Response_ShellCommand *>(receivedMsg)->getShellResponseData(sourcePort, destPort, data))
                                {
                                    m_pendingJobs.first()->shellCommandCallback(id, rssi, sourcePort, destPort, data);
                                }
                                else
                                {
                                    m_pendingJobs.first()->errorCallback(Client::MessageParseError);
                                }
                                emit releaseMPipe(this);
                                /// Check if there are any messages in the queue
                                if(m_pendingJobs.first()->m_commMessages.isEmpty())
                                {
                                    /// Job done, remove it from the queue
                                    delete m_pendingJobs.dequeue();
                                }/*
                                else
                                {
                                    /// There shouldn't be any messages in the queue anymore :/
                                    qDebug() << "Error. Done job still has messages in it's queue!";
                                }*/
                                state = sendPendingMessageState;
                            }
                            else //if(receivedMsg->DirectiveCMD() == ALP::DirCMD_UnknownResponse)
                            {
                                /// Erroneous DirCMD
                                /// @todo report to Controller
//                                emit logEvent("BasicCommunication: Erroneous response message received from tag ID: "
//                                              + ((MPipe_Response_Message*)receivedMsg)->getSenderID()
//                                              + " RSSI: " + QString::number(((MPipe_Response_Message*)receivedMsg)->getRSSI())
//                                              + ". Current job type: " + QString::number(m_pendingJobs.first()->m_type)
//                                              + ". Received message DirID: 0x" + QString::number(receivedMsg->DirectiveID(), 16)
//                                              + " & DirCMD: 0x" + QString::number(receivedMsg->DirectiveCMD(), 16));

                                m_pendingJobs.first()->errorCallback(Client::MessageParseError);
#ifdef USE_UI
                                emit rawOutput("BasicCommunication error. Received message had an erroneous DirCMD!");
#else
                                qDebug() << "Error. Received message had an erroneous DirCMD!";
#endif
//                                state = sendPendingMessageState;
                                run = false;
                            }
                        }
                        else if(receivedMsg->directiveId() == ALP::DirID_Agaidi)    /// Agaidi API messages
                        {
                            /// Since we don't receive response message(s) for broadcast messages, we wait for a TX done message from the server (gateway)
                            if(receivedMsg->directiveCmd() == ALP::DirCMD_TXDone && m_pendingJobs.first()->m_type == Job::broadcastShellcommandJob)
                            {
                                /// Check that the proper message was sent
                                /// @todo Check MPipe_Agaidi_TXDone::commandData also?
                                if(static_cast<const MPipe_Agaidi_TXDone *>(receivedMsg)->opCode()      == QueryAPI::Opcode_ApplicationShell &&
                                   static_cast<const MPipe_Agaidi_TXDone *>(receivedMsg)->commandType() == QueryAPI::CmdType_NA2PRequest )
                                {
//                                    emit logEvent("BasicCommunication: Broadcast Shell command successfully sent");

                                    /// Inform job "subscriber" that the message has been sent
                                    m_pendingJobs.first()->messageSentCallback(true);

                                    emit releaseMPipe(this);
                                    /// Check if there are any messages in the queue
                                    if(m_pendingJobs.first()->m_commMessages.isEmpty())
                                    {
                                        /// Job done, remove it from the queue
                                        delete m_pendingJobs.dequeue();
                                    }
                                    state = sendPendingMessageState;    /// Is this OK???
                                }
                                else
                                {
#ifdef USE_UI
                                    emit rawOutput("BasicCommunication error. Gateway reported an unexpected message type in TXDone message.");
#else
                                    qDebug() << "BasicCommunication error. Gateway reported an unexpected message type in TXDone message.";
#endif
                                    emit messageToController(*receivedMsg);
                                    run = false;
                                }
                            }
                            else if(receivedMsg->directiveCmd() == ALP::DirCMD_TXDone)
                            {
                                /// Relay rest of the TX Done messages to Controller
                                emit messageToController(*receivedMsg);
                                run = false;
                            }
                            else
                            {
#ifdef USE_UI
                                emit rawOutput("BasicCommunication error. Received an unknown/unsupported Agaidi API message.");
#else
                                qDebug() << "BasicCommunication error. Received an unknown/unsupported Agaidi API message.";
#endif
                                emit messageToController(*receivedMsg);
                                run = false;
                            }
                        }
                        else
                        {
                            /// Received some other message than the response message that we were waiting
                            /// It probably doesn't have anything to do with the current job so just relay it to Controller
                            emit messageToController(*receivedMsg);
#ifdef USE_UI
                            emit rawOutput("BasicCommunication warning. Received some other message than the response message that we were waiting for");
#else
                            qDebug() << "Warning. Received some other message than the response message that we were waiting for";
#endif
//                            state = sendPendingMessageState;
                            run = false;
                        }
                    }
                    else
                    {
                        /// Job is in a wrong state
                        /// @todo Relay message to Controller?
#ifdef USE_UI
                        emit rawOutput("BasicCommunication error. Job is in a wrong state!");
#else
                        qDebug() << "Error. Job is in a wrong state!";
#endif
//                        state = sendPendingMessageState;
                        run = false;
                    }
                }
                break;

            case sendPendingMessageState:
                /// Check if there are any pending jobs in the queue
                if(m_pendingJobs.isEmpty())
                {
                    run = false;
                    m_stateMachineRunning = false;
#ifdef Q_OS_UNIX
                    m_stateMachineStarted.tv_nsec = 0;
                    m_stateMachineStarted.tv_sec  = 0;
#endif
                }
                else
                {
                    /// Check if there are any messages in the pending job's message queue
                    if(m_pendingJobs.first()->m_commMessages.isEmpty())
                    {
                        /// No pending messages, exit the state machine
                        run = false;
                        if(m_pendingJobs.first()->m_state != Job::waitingForResponse)
                        {
                            /// Shouldn't happen?
#ifdef USE_UI
                            emit rawOutput("BasicCommunication error. Job is in a wrong state!");
#else
                            qDebug() << "Error. Job is in a wrong state!";
#endif
                            m_stateMachineRunning = false;
#ifdef Q_OS_UNIX
                            m_stateMachineStarted.tv_nsec = 0;
                            m_stateMachineStarted.tv_sec  = 0;
#endif
                            delete m_pendingJobs.dequeue();
                        }
                    }
                    else
                    {
                        /// Reserve MPipe (instantly returns with reserved=true if mpipe is already reserved to this)
                        bool reserved = false;
                        emit reserveMPipe(this, m_pendingJobs.first()->m_timeout, reserved);
                        /// Check if reserve was successful
                        if(!reserved)
                        {
#ifdef USE_UI
                            emit rawOutput("BasicCommunication error. Could not reserve MPipe");
#else
                            qDebug() << "ERROR. Could not reserve MPipe";
#endif
                            return;    /// @todo Report error (to controller?). Also purge the message queue?
                        }

                        emit sendMessage(this, *(m_pendingJobs.first()->m_commMessages.first()));

                        /// Special case! If we just sent a begin dialog/flood message then DON'T wait for a MPipe response to it
                        /// because those response messages screw up the crc in the radio message and are therefore not used!
                        /// (This might get changed in the future but for now we do it this way. The old way was to do this in the response handler)
                        if(m_pendingJobs.first()->m_commMessages.first()->directiveId() == ALP::DirID_System &&
                           (m_pendingJobs.first()->m_commMessages.first()->directiveCmd() == ALP::DirCMD_StartDialog ||
                            m_pendingJobs.first()->m_commMessages.first()->directiveCmd() == ALP::DirCMD_StartFlood))
                        {
//                            Client::SleeperThread::msleep(10);
//                            emit sendMessage(this, m_pendingJobs.first()->m_commMessages.first());
                            /// For some messages we don't wait for a radio response (mainly End Packet shell commands), so release the MPipe in that case and destroy the Job
                            if(!m_pendingJobs.first()->m_waitForRadioResponse)
                            {
                                /// Release MPipe
                                emit releaseMPipe(this);
                                /// Delete done Job
                                delete m_pendingJobs.dequeue();
                                /// Break here so we can check if we have a new job to run
                                break;
                            }
                            else
                            {
                                /// Set job state to waitingForResponse
                                m_pendingJobs.first()->m_state = Job::waitingForResponse;
                                /// Start the inventory timer if this was an inventory job
                                if(m_pendingJobs.first()->m_type == Job::inventoryJob)
                                {
                                    m_inventoryTimer.start();
                                }

                                /// Remove the last sent message from the queue
                                delete m_pendingJobs.first()->m_commMessages.dequeue();
                            }
                        }
//                        else
//                        {
//                            emit sendMessage(this, m_pendingJobs.first()->m_commMessages.first());
//                        }

                        /// Message sent, exit the state machine so a response can be received
                        run = false;
                    }
                }
                break;
        }   /// End of switch(state)
    }   /// End of while(run)
}

void BasicCommunication::errorHandler(Client::ErrorCode errorCode)
{
#ifdef USE_UI
    emit rawOutput("BasicCommunication::errorHandler. ErrorCode: " + QString::number(errorCode));
#else
    qDebug() << "BasicCommunication::errorHandler. ErrorCode:" << errorCode;
#endif
//    /// Release the mpipe just in case, DASH7Client object should release the mpipe in all error situations though(?)
    /// @note DASH7Client does NOT release the MPipe in error situations anymore!!
    emit releaseMPipe(this);
    QString jobtype;
    /// Emit error signal and remove the pending job (should we remove all the pending jobs if e.g. disconnected?)
    if(!m_pendingJobs.isEmpty())
    {
        /// Get a string representation of the current job type for error logging
        switch(m_pendingJobs.first()->m_type)
        {
            case Job::readJob:
                jobtype = "read data";
                break;

            case Job::writeJob:
                jobtype = "write data";
                break;

            case Job::inventoryJob:
                jobtype = "inventory";
                break;

            case Job::unicastShellcommandJob:
                jobtype = "unicast shell command";
                break;

            case Job::broadcastShellcommandJob:
                jobtype = "broadcast shell command";
                break;

            default:
                jobtype = "unknown";
                break;
        }

        m_pendingJobs.first()->errorCallback(errorCode);
        delete m_pendingJobs.dequeue();
    }
    m_stateMachineRunning = false;
#ifdef Q_OS_UNIX
    m_stateMachineStarted.tv_nsec = 0;
    m_stateMachineStarted.tv_sec  = 0;
#endif

    /// If the error code was Disconnected, then don't handle the next job in queue
    if(errorCode == Client::Disconnected)
    {
        emit logEvent(Client::ErrorEvent, "BasicCommunication: Error. Could not handle " + jobtype + " job", "Serial port was disconnected");
    }
    else if (errorCode == Client::Timeout)
    {
//        emit logEvent("BasicCommunication: Error. Timeout while waiting for response to " + jobtype + " message.");
        /// If there is still pending jobs handle them (?)
        if(!m_pendingJobs.isEmpty())
        {
            emit startStateMachine(true);
        }
    }
    /// @note Do we need to do anything else here?
}

void BasicCommunication::inventoryTimeout()
{
    /// Release the MPipe
    emit releaseMPipe(this);
    /// Check if there are any jobs in the queue (should be!)
    if(!m_pendingJobs.isEmpty())
    {
        /// Check if the pending job is an inventory job (again, it should be!)
        if(m_pendingJobs.first()->m_type == Job::inventoryJob)
        {
            /// Send response to the caller
            m_pendingJobs.first()->inventoryCallback(m_tempInventoryList);
            /// Remove pending inventory job
            delete m_pendingJobs.dequeue();
        }
        else
        {
#ifdef USE_UI
            emit rawOutput("BasicCommunication error. Inventory done but no pending inventory job found");
#else
            qDebug() << "Error. Inventory done but no pending inventory job found";
#endif
        }
    }
    /// If no more pending jobs, "turn off" state machine
    if(m_pendingJobs.isEmpty())
    {
        m_stateMachineRunning = false;  /// Is this ok?
#ifdef Q_OS_UNIX
        m_stateMachineStarted.tv_nsec = 0;
        m_stateMachineStarted.tv_sec  = 0;
#endif
    }
    /// Clear temporary inventory data
    m_tempInventoryList.clear();
}

void BasicCommunication::flushJobQueue()
{
    emit releaseMPipe(this);    /// Justin case (lol)
    while(!m_pendingJobs.isEmpty())
    {
        delete m_pendingJobs.dequeue();
    }
    m_stateMachineRunning = false;
}
