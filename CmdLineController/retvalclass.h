/// This class is just a very simple and very ugly way to get proper return values from the command line Controller software
#include <QtCore/QCoreApplication>
#include <QImage>
#include <QTimer>
#include <QQueue>
#include "basiccommunicationinterface.h"
#include "displaydeviceinterface.h"
#include "dash7endpointinterface.h"
#include "mpipemessage.h"
//#include "mpipemessage_metatype_declaration.h"
#include "responsemessages.h"
#include "agaidiapimessages.h"
#include "datacompressor.h"

#define MAX_PAYLOAD_SIZE 150

enum TagState
{
    State_Idle,
    State_NewImagePending,
    State_NewImageSending,
    State_ShowImagePending,
    State_ShowImageSending,
    State_NewTextPending,
    State_NewTextSending,
    State_EndPacket
};

class RetValClass : public QObject
{
    Q_OBJECT
public:
    RetValClass(QObject *parent = 0);
    RetValClass(com::agaidi::BasicCommunication *m_comm, com::agaidi::DisplayDevice *m_disp, com::agaidi::DASH7Endpoint *endpoint, QImage *image, QObject *parent = 0);

public slots:
    void error()
    {
        m_comm->setNetworkFrameFlags(0x00);
        m_comm->setNetworkFrameFlagMask(0x00);
        QCoreApplication::exit(1);
    }

    void ok()
    {
        m_comm->setNetworkFrameFlags(0x00);
        m_comm->setNetworkFrameFlagMask(0x00);
        QCoreApplication::exit(0);
    }

    void result(bool state)
    {
        if(state)
        {
            if(m_state == State_NewImageSending)
            {
                m_comm->setClientResponseTimeout(5000);
//                m_comm->setFlags(0x00);
//                m_comm->setFlagMask(0x00);
                m_disp->showImage(m_uid.toULongLong(0, 16), false, 0);
//                m_jobrunning = false;
                m_state = State_ShowImageSending;
            }
            else if(m_state == State_ShowImageSending || m_state == State_NewTextSending)
            {
//                m_state = State_NewImagePending;
                m_comm->setClientResponseTimeout(150);
                m_comm->setNetworkFrameFlags(0x00);
                m_comm->setNetworkFrameFlagMask(0x00);
                m_endpoint->endPacket(m_uid.toULongLong(0, 16), false);
                m_state = State_EndPacket;
//                QCoreApplication::exit(0);
            }
        }
        else
        {
//            if(m_state == State_NewImageSending)
//            {
//                m_state = State_NewImagePending;
//            }
//            else if(m_state == State_ShowImageSending)
//            {
//                m_state = State_ShowImagePending;
//            }

            m_jobrunning = false;
            m_comm->setNetworkFrameFlags(0x00);
            m_comm->setNetworkFrameFlagMask(0x00);
            QCoreApplication::exit(1);
        }
    }

    void announcementOfFile(const MPipeMessage &msg)
    {
//        QElapsedTimer m_test;
//        m_test.start();
//        QImage *image;
        /// Check if the message is an announcement of file message
        if(msg.DirectiveID() == ALP::DirID_Response && msg.DirectiveCMD() == ALP::DirCMD_AnnouncementOfFile)
        {
            /// Stop timeout timer
//            m_listenTimer->stop();
            if(m_state == State_NewImagePending)
            {
                    /// Change timeout value
                    m_comm->setClientResponseTimeout(1000);
                    /// Change Session flags & mask
                    m_comm->setNetworkFrameFlags(0x80);
                    m_comm->setNetworkFrameFlagMask(0x80);


                    /// Get the UID of the tag
                    m_uid = ((MPipe_AnnouncementOfFile*)&msg)->getID();

                    /// Add new job to Client
//                    quint32 jobNo = m_comm->addJob(Job::shellcommandJob);

//                    /// Calculate the total packet amount
//                    quint16 totalPkts = (m_imageData.size() / MAX_PAYLOAD_SIZE) + ((m_imageData.size() % MAX_PAYLOAD_SIZE) > 0);
//                    QByteArray shellData;

                    /// Populate message queue
//                    MPipe_Agaidi_SendDataMessage msg(true);
//                    msg.setSessionData(0x10, 0xFF, 0xFF, 0x80, 0x80, 200);
//                    msg.setAddressOption(SystemAPI::UNICAST);
//                    msg.setUID(0x1DAAAA1DBBBBBBB6);
//                    msg.setDialogData(150, QByteArray());

//                    MPipe_System_StartDialog strtDlg(false);

//                    for(quint16 i = 0; i < totalPkts; i++)
//                    {
//                        /// Payload length
//                        if(i < (totalPkts - 1)) shellData.append(MAX_PAYLOAD_SIZE);
//                        else              shellData.append(m_imageData.size() % MAX_PAYLOAD_SIZE);
//                        /// Packet number
//                        shellData.append(*((quint8*)(&i)+1));
//                        shellData.append(*(quint8*)&i);
//                        /// Total packet amount
//                        shellData.append(*((quint8*)(&totalPkts)+1));
//                        shellData.append(*(quint8*)&totalPkts);
//                        /// Data Type
//                        shellData.append((char)0x40);
//                        /// Index/Header
//                        shellData.append((char)0);
//                        /// Payload
//                        shellData.append(&m_imageData.data()[MAX_PAYLOAD_SIZE*(i)],
//                                         (i < totalPkts ? MAX_PAYLOAD_SIZE : (m_imageData.count() % MAX_PAYLOAD_SIZE)) );

                //        job.m_shellDataList.append(shellData);
//                        msg.setShellData(0x15, 0x15, shellData);
//                        msg.setUnicastData(0x10, 0xFF, 0xFF, 0x80, 0x80, 200,
//                                           m_uid,
//                                           150, QByteArray(),
//                                           0x11, 0x11, shellData);

//                        if(!m_comm->addMessageToJob(jobNo, msg))
//                        {
//                            qFatal("ERROR! :(");
//                        }
//                        if(!m_comm->addMessageToJob(jobNo, strtDlg))
//                        {
//                            qFatal("ERROR! :(");
//                        }
//                        shellData.clear();
//                    }

//                    m_comm->runJob(jobNo);


                    m_disp->uploadImage(m_uid.toULongLong(0, 16), false, 0, m_image->width(), m_image->height(), m_image->depth(), 0x02, m_imageData);
                    m_state = State_NewImageSending;
        //            m_jobrunning = true;

            }
            else if (m_state == State_NewTextPending)
            {
                m_comm->setClientResponseTimeout(150);
                m_comm->setNetworkFrameFlags(0x80);
                m_comm->setNetworkFrameFlagMask(0x80);
                /// Get the UID of the tag
                m_uid = ((MPipe_AnnouncementOfFile*)&msg)->getID();
                m_disp->uploadText(m_uid.toULongLong(0, 16), false, 1, "asdfasdfasdf");
                m_state = State_NewTextSending;
            }
            else if (m_state == State_ShowImageSending)
            {
                m_comm->setClientResponseTimeout(5000);
                m_comm->setNetworkFrameFlags(0x80);
                m_comm->setNetworkFrameFlagMask(0x80);
                m_disp->showImage(m_uid.toULongLong(0, 16), false, 0);
    //                m_jobrunning = false;
                m_state = State_ShowImageSending;
            }
            else if(m_state == State_EndPacket)
            {
                m_comm->setClientResponseTimeout(150);
                m_comm->setNetworkFrameFlags(0x00);
                m_comm->setNetworkFrameFlagMask(0x00);
                m_endpoint->endPacket(m_uid.toULongLong(0, 16), false);
                m_state = State_EndPacket;
            }
            else if(m_state == State_Idle)
            {

            }
        }
//        delete image;
//        qDebug() << "msecs elapsed: " << m_test.elapsed();
    }

    void startTimer(int interval = 10000);

signals:
    void quit();

    void setFlags(uchar flags);
    void setFlagMask(uchar mask);

private:
    com::agaidi::BasicCommunication *m_comm;
    com::agaidi::DisplayDevice      *m_disp;
    com::agaidi::DASH7Endpoint      *m_endpoint;
    QQueue<MPipeMessage>            m_messagequeue;
    bool m_jobrunning;
    QString m_uid;
    QImage *m_image;
    QTimer *m_listenTimer;
    QByteArray m_imageData;
    TagState m_state;
};

