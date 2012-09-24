#include <QtCore/QCoreApplication>
#include <QDBusConnection>
#include <QImage>
#include <QTimer>
#include "retvalclass.h"
#include "stdio.h"
#include "displaydeviceinterface.h"
#include "basiccommunicationinterface.h"
#include "dash7clientinterface.h"
#include "dash7serverinterface.h"
#include "dash7endpointinterface.h"
#include "stdlib.h"
#include "argtable2.h"
#include "datacompressor.h"
#include "mpipemessage.h"
#include "agaidiapimessages.h"

#define CLIENT_SERVICE "com.agaidi.Client"
#define DISPLAY_PATH   "/DisplayDevice"
#define COMM_PATH      "/BasicCommunication"
#define CLIENT_PATH    "/DASH7Client"
#define SERVER_PATH    "/DASH7Server"
#define ENDPOINT_PATH  "/DASH7Endpoint"


bool getID(QByteArray& ID);


/// @todo Make an array for these (and for the argtables?)
struct arg_end *end1, *end2, *end3, *end4;


struct arg_str  *upload, *show, *_delete, *uid, *vid, *compression, *channelID, *reconnectSP;
struct arg_file *fileName;
struct arg_lit  *flood, *help, *erase, *listen, *test;
struct arg_int  *dataIndex, *timeout/*, *test*/;

int main(int argc, char *argv[])
{
    MPipeMessage::registerMetaType();

    QCoreApplication a(argc, argv);
    /// Default value
//    retval = 0;
//    QTimer timeoutTimer;
//    timeoutTimer.setSingleShot(true);

    /// Open D-Bus connection
    QDBusConnection connection = QDBusConnection::sessionBus();

    com::agaidi::DisplayDevice display(CLIENT_SERVICE, DISPLAY_PATH, connection);
    if(!display.isValid()) qFatal("Failed to connect to Client through dbus");
    com::agaidi::BasicCommunication comm(CLIENT_SERVICE, COMM_PATH, connection);
    if(!comm.isValid()) qFatal("Failed to connect to Client through dbus");
    com::agaidi::DASH7Client client(CLIENT_SERVICE, CLIENT_PATH, connection);
    if(!client.isValid()) qFatal("Failed to connect to Client through dbus");
    com::agaidi::DASH7Server server(CLIENT_SERVICE, SERVER_PATH, connection);
    if(!server.isValid()) qFatal("Failed to connect to Client through dbus");
    com::agaidi::DASH7Endpoint endpoint(CLIENT_SERVICE, ENDPOINT_PATH, connection);
    if(!endpoint.isValid())
    {
        qFatal("Failed to connect to Client through dbus");
    }

    QImage retValImage("output.bmp");
    RetValClass derp(&comm, &display, &endpoint, &retValImage, &a);
//    QTimer listenTimer;

    /// Connect job done signals
    /// @todo print results
    QObject::connect(&display, SIGNAL(result(bool)), &derp, SLOT(result(bool)));
    QObject::connect(&comm, SIGNAL(inventoryResult(QDBusVariant)), &derp, SLOT(ok()));
    QObject::connect(&comm, SIGNAL(messageToController(MPipeMessage)), &derp, SLOT(ok()));
    QObject::connect(&comm, SIGNAL(readResult(qulonglong,uchar,uchar,uchar,QByteArray)), &derp, SLOT(ok()));
    QObject::connect(&comm, SIGNAL(shellCommandResult(qulonglong,uchar,uchar,uchar,QByteArray)), &derp, SLOT(ok()));
    QObject::connect(&comm, SIGNAL(writeResult(qulonglong,uchar,uchar,int)), &derp, SLOT(ok()));
    QObject::connect(&comm, SIGNAL(error(int)), &derp, SLOT(error()));
    QObject::connect(&endpoint, SIGNAL(shellCommandResult(qulonglong,uchar,uchar,bool,QByteArray)), &derp, SLOT(ok()));
//    QObject::connect(&client, SIGNAL(messageToController(const MPipeMessage&)), &derp, SLOT(announcementOfFile(const MPipeMessage&)));


    /// Reconnect serial port should accept optionally a new serial port name as value
    reconnectSP = arg_str0(NULL, "reconnect-serial-port", NULL, "Reconnects the serial port. If a port name is given tries to connect to that one"),
    reconnectSP->hdr.flag |= ARG_HASOPTVALUE;

    test = arg_lit0(NULL, "test", "test");

    /// Command 1: Upload data
    void *argtable1[] = {
        test,
        help        = arg_lit0(NULL,"help", "display this help and exit"),
        listen      = arg_lit0("lL", "listen", "Listen to data from D-BUS"),
        timeout     = arg_int0("tT", "timeout", NULL, "Communication timeout in msecs"),
        upload      = arg_str1(NULL, "upload", NULL, "Upload data"),
        uid         = arg_str0("uU", "UID", NULL, "Tag UID"),
        vid         = arg_str0("vV", "VID", NULL, "Tag VID"),
        fileName    = arg_file1(NULL, "filename", NULL, "Name of the data file" ),
        dataIndex   = arg_int1(NULL, "data-index", NULL,"Data index"),
        compression = arg_str0(NULL, "compression", NULL, "Compression"),
        flood       = arg_lit0("fF", "flood", "Flood"),
        channelID   = arg_str0("cC", "channel-id", NULL, "Radio channel ID (in hexadecimal)"),
        reconnectSP,
        end1        = arg_end(20)
    };

//    /// Command 2: Upload layout
//    void *argtable2[] = {
//        help         = arg_lit0(NULL,"help", "display this help and exit"),
//        uploadLayout = arg_rex1(NULL, NULL, "upload-layout", NULL, NULL, NULL),
//        uid,
//        vid,
//        fileName,
//        dataIndex,
//        flood,
//        end2 = arg_end(20),
//    };

    /// Command 2: Show data
    void *argtable2[] = {
        test,
        help,
        listen,
        timeout,
        show        = arg_str1(NULL, "show", NULL, "Show data on display"),
        uid         /*= arg_str0("uU", "UID", NULL, "Tag UID")*/,
        vid         /*= arg_str0("vV", "VID", NULL, "Tag VID")*/,
        dataIndex   /*= arg_int0(NULL, "data-index", NULL,"Data index")*/,
        flood       /*= arg_lit0("fF", "flood", "Flood")*/,
        channelID,
        reconnectSP,
        end2        = arg_end(20)
    };

    /// Command 3: Delete data
    void *argtable3[] = {
        test,
        help,
        listen,
        timeout,
        _delete     = arg_str1(NULL, "delete", NULL, "Delete data from memory"),
        uid,
        vid,
        dataIndex,
        flood,
        channelID,
        reconnectSP,
        end3        = arg_end(20)
    };

    /// Command 4: Erase flash
    void *argtable4[] = {
        test,
        help,
        listen,
        timeout,
        erase       = arg_lit1(NULL, "erase-flash", "Erase all display data from memory"),
        uid,
        vid,
        flood,
        channelID,
        reconnectSP,
        end4        = arg_end(20)
    };


    /// Parse arguments
    int nerrors1 = arg_parse(argc,argv,argtable1);
    int nerrors2 = arg_parse(argc,argv,argtable2);
    int nerrors3 = arg_parse(argc,argv,argtable3);
    int nerrors4 = arg_parse(argc,argv,argtable4);

    /// TESTING
    /*if(test->count > 0)
    {
        MPipe_Agaidi_SendDataMessage msg(true);
        msg.setSessionData(0x10, 0xFF, 0xFF, 0x80, 0x80, 200);
        msg.setAddressOption(SystemAPI::UNICAST);
        msg.setUID(0x1DAAAA1DBBBBBBB6);
        msg.setDialogData(150, QByteArray());
        msg.setShellData(0x15, 0x15, QByteArray("LOL", 3));

        quint32 jobNo = comm.addJob(Job::shellcommandJob);

        if(!comm.addMessageToJob(jobNo, msg))
        {
            qFatal("ERROR");
        }

        comm.runJob(jobNo);

//        return 0;
        goto eventloop;
    }*/


    /// special case: '--help' takes precedence over error reporting
    if (help->count > 0)
    {
        printf("Usage: D7Cont\t");
        arg_print_syntax(stdout,argtable1,"\n\t\t");
        arg_print_syntax(stdout,argtable2,"\n");
        arg_print_glossary(stdout,argtable1,"  %-30s %s\n");
//        printf("\nThe backup suffix is \"~\", unless set with --suffix or SIMPLE_BACKUP_SUFFIX.\n"
//               "The version control method may be selected via the --backup option or through\n"
//               "the VERSION_CONTROL environment variable.  Here are the values:\n\n"
//               "  none, off       never make backups (even if --backup is given)\n"
//               "  numbered, t     make numbered backups\n"
//               "  existing, nil   numbered if numbered backups exist, simple otherwise\n"
//               "  simple, never   always make simple backups\n\n"
//               "Report bugs to <foo@bar>.\n");
//        exitcode=0;
//        goto exit;
        return 0;
    }
    /// special case: '--reconnect-serial-port' Reestablish (disconnect&connect) the serial port connection
    if(reconnectSP->count > 0)
    {
        QString spName(reconnectSP->sval[0]);
        /// If there is a new serial port name then change it
        if(spName.length() > 0)
        {
            client.setSerialportName(spName);
        }
        client.closeSerialport();
        client.openSerialport();
        return 0;
    }

    /// special case: '--channel-id' Change both the server hold scan channel ID & the send channel ID of the Client
    if(channelID->count > 0)
    {
        quint8 _channelID, _timeout, tempID;
        quint16 _nextscan;
        bool _fgscan, _multip;

        /// Parse new channel ID
        QByteArray temp;
        temp.append(channelID->sval[0]);
        if(temp.left(2) == "0x")
        {
            temp = temp.right(temp.length() - 2);
        }
        _channelID = temp.toUShort(NULL, 16);

        /// We assume that there is only one hold scan channel (is there always just one?)
        if(server.getHoldScanChannel(0, tempID, _fgscan, _multip, _timeout, _nextscan))
        {
            if(server.editHoldScanChannel(0, _channelID, _fgscan, _multip, _timeout, _nextscan))
            {
                comm.setChannelID(_channelID);
            }
            else qFatal("Error. Failed to write new hold scan channel");
        }
        else qFatal("Error. Failed to read current hold scan channel");
    }

    /// special case: '--listen'. If set then forget other arguments and just go to the event loop
    /// @todo Make the interface class for DASH7Client so we can receive messages from the Client properly
    if(listen->count == 0)
    {
//    QImage image;

        /// Check which command was called (if any)
        if (nerrors1==0)    /// Upload data
        {
            QByteArray ID;
            getID(ID);

            /// Check if the timeout parameter was inputted
            if(timeout->count > 0)
            {
                comm.setClientResponseTimeout((ushort)timeout->ival[0]);
            }

            /// Check data type
            QByteArray dataType(upload->sval[0]);
            dataType.toLower();
            if(dataType == "image")
            {
                /// Open the image file
                QImage image(fileName->filename[0]);
                QByteArray imageData;
                /// Remove possible extra 0-bytes from end of each line
                if((image.bytesPerLine() - (image.width() / 8)) > 0)
                {
                    /// Allocate memory for the QByteArray beforehand
                    imageData.reserve((image.width() / 8) * image.height() + 1);

                    for(int i = 0; i < image.height(); i++)
                    {
                        imageData.append((char*)image.scanLine(i), (image.width() / 8));
                    }
                }
                else
                {
#if QT_VERSION >= 0x040700
                    imageData.setRawData((char*)image.bits(), image.byteCount());
#else
                    imageData.append((char*)image.bits(), image.byteCount());
#endif
                }

                /// Check if we want to compress the image
                if(compression->count > 0)
                {
                    QByteArray compressionType(compression->sval[0]);
                    compressionType.toLower();
                    if(compressionType == "lzg")
                    {
//                        QByteArray imageData((char*)image.bits(), image.byteCount());
                        DataCompressor::compressData(0x02, imageData);

                        display.uploadImage(ID.toULongLong(NULL, 16), (bool)flood->count, dataIndex->ival[0], image.width(),
                                            image.height(), image.depth(), 0x02, imageData);
                    }
                    else
                    {
                        qFatal("Error. Wrong or unsupported image compression type");
                    }
                }
                else
                {
                    /// Run Command
                    display.uploadImage(ID.toULongLong(NULL, 16), (bool)flood->count, dataIndex->ival[0], image.width(),
                                        image.height(), image.depth(), 0x00, imageData);
//                    display.uploadImage(ID.toULongLong(NULL, 16), (bool)flood->count, dataIndex->ival[0], 0, image);
                }
            }
            else if(dataType == "layout")
            {
                /// Open the layout file
                QFile file(fileName->filename[0]);
                if(!file.open(QIODevice::ReadOnly))
                {
                    qFatal("Error. Failed to open layout file");
                }
                QByteArray uploadData = file.readAll();

                /// Run Command
                display.uploadLayout(ID.toULongLong(NULL, 16), (bool)flood->count, dataIndex->ival[0], uploadData);
            }
            else if(dataType == "text")
            {
                /// @todo Add a possibility to give text data on the command line
                /// Open the text file
                QFile file(fileName->filename[0]);
                if(!file.open(QIODevice::ReadOnly))
                {
                    qFatal("Error. Failed to open text file");
                }
                QByteArray uploadData = file.readAll();

                /// Run Command
                display.uploadText(ID.toULongLong(NULL, 16), (bool)flood->count, dataIndex->ival[0], uploadData);
            }
            else if(dataType == "image-placeholder")
            {
                /// Open the placeholder file
                QFile file(fileName->filename[0]);
                if(!file.open(QIODevice::ReadOnly))
                {
                    qFatal("Error. Failed to open placeholder file");
                }
                QByteArray uploadData = file.readAll();
                /// @todo parse uploadData

                /// Run Command
                display.uploadImagePlaceholder(ID.toULongLong(NULL, 16), (bool)flood->count, dataIndex->ival[0], uploadData);
            }
            else if(dataType == "text-placeholder")
            {
                /// Open the placeholder file
                QFile file(fileName->filename[0]);
                if(!file.open(QIODevice::ReadOnly))
                {
                    qFatal("Error. Failed to open placeholder file");
                }
                QByteArray uploadData = file.readAll();
                /// @todo parse uploadData

                /// Run Command
                display.uploadTextPlaceholder(ID.toULongLong(NULL, 16), (bool)flood->count, dataIndex->ival[0], uploadData);
            }
            else if(dataType == "compression")
            {
                /// Open the compression file
                QFile file(fileName->filename[0]);
                if(!file.open(QIODevice::ReadOnly))
                {
                    qFatal("Error. Failed to open compression file");
                }
                QByteArray uploadData = file.readAll();

                /// Run Command
                display.uploadCompression(ID.toULongLong(NULL, 16), (bool)flood->count, dataIndex->ival[0], uploadData);
            }
            else
            {
                qFatal("Error. Wrong data type.");
            }
        }
        else if(nerrors2 == 0)  /// Show data
        {
            QByteArray ID;
            getID(ID);

            /// Check if the timeout parameter was inputted
            if(timeout->count > 0)
            {
                comm.setClientResponseTimeout((ushort)timeout->ival[0]);
            }

            /// Check data type
            QByteArray dataType(show->sval[0]);
            dataType.toLower();
            if(dataType == "image")
            {
                /// Run Command
                display.showImage(ID.toULongLong(NULL, 16), (bool)flood->count, dataIndex->ival[0]);
            }
            else if(dataType == "layout")
            {
                /// Run Command
                display.showLayout(ID.toULongLong(NULL, 16), (bool)flood->count, dataIndex->ival[0]);
            }
            else if(dataType == "text")
            {
                /// Run Command
                display.showText(ID.toULongLong(NULL, 16), (bool)flood->count, dataIndex->ival[0]);
            }
            else
            {
                qFatal("Error. Wrong data type.");
            }
        }
        else if(nerrors3 == 0)  /// Delete data
        {
            QByteArray ID;
            getID(ID);

            /// Check if the timeout parameter was inputted
            if(timeout->count > 0)
            {
                comm.setClientResponseTimeout((ushort)timeout->ival[0]);
            }

            /// Check data type
            QByteArray dataType(_delete->sval[0]);
            dataType.toLower();
            if(dataType == "image")
            {
                /// Run Command
                display.deleteContent(ID.toULongLong(NULL, 16), (bool)flood->count, Client::ImageType, dataIndex->ival[0]);
            }
            else if(dataType == "layout")
            {
                /// Run Command
                display.deleteContent(ID.toULongLong(NULL, 16), (bool)flood->count, Client::LayoutType, dataIndex->ival[0]);
            }
            else if(dataType == "text")
            {
                /// Run Command
                display.deleteContent(ID.toULongLong(NULL, 16), (bool)flood->count, Client::TextType, dataIndex->ival[0]);
            }
            else if(dataType == "image-placeholder")
            {
                /// Run Command
                display.deleteContent(ID.toULongLong(NULL, 16), (bool)flood->count, Client::ImagePHType, dataIndex->ival[0]);
            }
            else if(dataType == "text-placeholder")
            {
                /// Run Command
                display.deleteContent(ID.toULongLong(NULL, 16), (bool)flood->count, Client::TextPHType, dataIndex->ival[0]);
            }
            else if(dataType == "compression")
            {
                /// Run Command
                display.deleteContent(ID.toULongLong(NULL, 16), (bool)flood->count, Client::CompressionType, dataIndex->ival[0]);
            }
            else
            {
                qFatal("Error. Wrong data type.");
            }
        }
        else if(nerrors4 == 0)  /// Erase data @todo Put all BasicCommunication stuff in this if-block?
        {
            QByteArray ID;
            getID(ID);

            /// Check if the timeout parameter was inputted
            if(timeout->count > 0)
            {
                comm.setClientResponseTimeout((ushort)timeout->ival[0]);
            }

            /// Run command
            QByteArray temp;
            comm.shellCommand(ID.toULongLong(NULL, 16), 0x15, 0x15, temp, (bool)flood->count, true);
        }
        else
        {
            arg_print_errors(stdout, end4, "D7Cont");
            /// @todo Check the commands for erroneus inputs (or something)
            qFatal("Error. You didn't enter any commands");
            return -1;
        }
    }
    else
    {
        /// Listen to announcement of file messages
        QObject::connect(&client, SIGNAL(messageToController(const MPipeMessage&)), &derp, SLOT(announcementOfFile(const MPipeMessage&)));
        /// Start listen timer
        derp.startTimer(30000);
    }



eventloop:

    int retval = a.exec();

    /// Free argtable memory
//    arg_freetable(argtable1, sizeof(argtable1)/sizeof(argtable1[0]));
//    arg_freetable(argtable2, sizeof(argtable2)/sizeof(argtable2[0]));
    /// Structs must be deallocated one by one because several argtables use the same structs
    delete upload;
    delete show;
    delete _delete;
    delete uid;
    delete vid;
    delete compression;
    delete channelID;
    delete reconnectSP;
    delete fileName;
    delete flood;
    delete help;
    delete erase;
    delete listen;
    delete dataIndex;
    delete timeout;
    delete test;

    comm.setNetworkFrameFlags(0x00);
    comm.setNetworkFrameFlagMask(0x00);

//    qDebug() << "Retval = " << retval;
    return retval;
}

bool getID(QByteArray& ID)
{
    ID.clear();
    /// Hooray for global variables!...
    if(uid->count == 1) /// Parse UID
    {
        ID.append(uid->sval[0]);
    }
    else if(vid->count == 1)    /// Parse VID
    {
        qFatal("Error, VID not implemented yet");
        return false;
    }
    else    /// No UID or VID
    {
        qFatal("Error, you must input an UID or a VID");
        return false;
    }
    /// If the ID string has 0x in the beginning, remove it
    if(ID.left(2) == "0x")
    {
        ID = ID.right(ID.length() - 2);
    }
    return true;
}


