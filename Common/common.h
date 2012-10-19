#ifndef COMMON_H
#define COMMON_H


#include <QThread>
#include <QDBusArgument>
//#include <QImage>

//struct DeviecSettings
//{

//};

namespace Client
{
//    enum ClientObject
//    {
//        None,
//        Server,
//        Communication,
//        GUI,
//        Sync
//    };

    enum ErrorCode
    {
        Timeout           = 0,
        Disconnected      = 1,
        MessageParseError = 2,
        RadioError        = 3
    };

    enum Compression
    {
        NoCompression = 0,
        CCITT3        = 1,
        LZ77          = 2
    };

    enum ShellCommandPort
    {
        ShowLayoutPort          = 0x10,
        UploadDataPort          = 0x11,
        DeleteDataPort          = 0x12,
        ShowImagePort           = 0x13,
        ShowTextPort            = 0x14,
        EraseFlashPort          = 0x15,
        EndPacketPort           = 0x16,
        ShowScreenPort          = 0x17,

        NetworkSyncMessagePort  = 0x40,
        UploadDataResponsePort  = 0x41,

        ErrorPort               = 0x50,
        ErrorPacketMissingPort  = 0x51,

        StoreMirrorPort         = 0x61
    };


    class SleeperThread : public QThread
    {
    public:
        static void msleep(unsigned long msecs)
        {
            QThread::msleep(msecs);
        }

        static void usleep(unsigned long usecs)
        {
            QThread::usleep(usecs);
        }
    };


    enum ContentType
    {
        ImagePHType       = 0x01,
        TextPHType        = 0x02,
        LayoutType        = 0x03,
        CompressionType   = 0x10,
        FontType          = 0x20,
        TextType          = 0x30,
        ImageType         = 0x40,
        ScreenType        = 0x50,
        FirmwareGeckoType = 0x60,
        FirmwareCC430Type = 0x70,
        RTLSRuleType      = 0x80,
        AreaRuleType      = 0x90
    };

    enum EventType
    {
        NormalEvent   = 0,
        ErrorEvent    = 1,
        SecurityEvent = 2
    };
}




///// Marshall the QImage data into a D-Bus argument
//QDBusArgument &operator<<(QDBusArgument &argument, const QImage &image)
//{
//    argument.beginStructure();
//    argument << image.byteCount();
//    for(int i = 0; i < image.byteCount(); i++)
//    {
//        argument << image.bits()[i];
//    }
//    argument << image.width();
//    argument << image.height();
//    argument << image.bytesPerLine();
//    argument << (int)image.format();
//    argument.endStructure();
//    return argument;
//}

///// Retrieve the QImage data from the D-Bus argument
///// @warning The image buffer must be manually deleted after use!!!
//const QDBusArgument &operator>>(const QDBusArgument &argument, QImage &image)
//{
//    int byteCount, width, height, bytesPerLine, format;

//    argument.beginStructure();

//    argument >> byteCount;
//    uchar *buffer = new uchar[byteCount];
//    for(int i = 0; i < byteCount; i++)
//    {
//        argument >> buffer[i];
//    }
//    argument >> width;
//    argument >> height;
//    argument >> bytesPerLine;
//    argument >> format;

//    argument.endStructure();
//    image = QImage(buffer, width, height, bytesPerLine, (QImage::Format)format);
//    return argument;
//}

#endif // COMMON_H
