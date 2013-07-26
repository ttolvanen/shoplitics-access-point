#ifndef COMMON_H
#define COMMON_H


#include <QThread>

/// @todo move this to a separate header file?
#define VERSION "1.1.0 Beta"

#define HTTP_COMPRESS

namespace Client
{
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

        ResetBeaconPort         = 0x1B,

        NetworkSyncMessagePort  = 0x40,
        UploadDataResponsePort  = 0x41,

        ErrorPort               = 0x50,
        ErrorPacketMissingPort  = 0x51,

        StoreMirrorPort         = 0x61
    };


    class SleeperThread : public QThread
    {
    public:
        static void sleep(unsigned long secs)
        {
            QThread::sleep(secs);
        }

        static void msleep(unsigned long msecs)
        {
            QThread::msleep(msecs);
        }

        static void usleep(unsigned long usecs)
        {
            QThread::usleep(usecs);
        }

    private:
        SleeperThread();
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

namespace Compression
{
    /// \brief zlibtoGzip will remove zlib header & footer from and add gzip header & footer to the given data
    /// \note Only use this with (deflate) compressed data
    /// \todo Check the checksum in the given data
    /// \return
    ///
    inline void zlibtoGzip(QByteArray &data, quint32 crc32, quint32 originalSize)
    {
        /// Get compression level from zlib header
        char compLevel = data.data()[1] >> 6;
        if     (compLevel == 3) compLevel = 2;
        else if(compLevel == 0) compLevel = 4;
        else                    compLevel = 0;
        /// Remove zlib header & footer
        data.remove(0, 2);
        data.remove(data.length() - 4, 4);

        QByteArray temp;
        /// Magic number
        temp.append(0x1F);
        temp.append(0x8B);
        /// Compression method (deflate)
        temp.append(8);
        /// Flags
        temp.append((char)0);
        /// File modfication time
        temp.append((char)0);
        temp.append((char)0);
        temp.append((char)0);
        temp.append((char)0);
        /// Compression level
        temp.append(compLevel);
        /// OS (Unix)
        temp.append(3);

        /// Add header to data
        data.prepend(temp);

        /// Construct footer
        temp.clear();
        temp.append((char *)&crc32, 4);
        temp.append((char *)&originalSize, 4);

        /// Add footer to data
        data.append(temp);
    }
}

#endif // COMMON_H
