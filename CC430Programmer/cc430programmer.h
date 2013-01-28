#ifndef CC430PROGRAMMER_H
#define CC430PROGRAMMER_H

#include <termios.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <stdlib.h>

#include <QByteArray>
#include <QString>
#include <qendian.h>
#include <QDebug>
//#include "qextserialport.h"

/* Timing settings (delay inaccurate but relative!) */
#define RST_DELAY          2000  // [us]
#define TST_PULSE_1        1     // [us]
#define TST_LOW            2     // [us]
#define TST_PULSE_2        2     // [us]
#define BSL_SETTLING       100   // [ms]

/* Delay after cmd (delay inaccurate but relative!) */
#define CMD_FULL           20    // [ms]
#define CMD_NOPAY          8     // [ms]
#define CMD_NOPAYNOADDR    40    // [ms]
#define CMD_NOADDR         100   // [ms]

/* CC430 memory configuration */
#define BLOCK_SIZE         64

//#define NEW_AP

/* Header bytes of cmd types */
enum FP_len
{
   HDR_L    = 5,
   CMD_L    = 1,
   ADDR_L   = 3
};

/* BSL Core Command Structure */
enum BSL_CoreCMD
{
   RX_DATABLK        = 0x10,
   RX_DATABLK_FAST   = 0x1B,
   RX_PASSWORD       = 0x11,
   ERASE_SEGMENT     = 0x12,
   UNLOCK_LOCK_INFO  = 0x13,
   MASS_ERASE        = 0x15,
   CRC_CHECK         = 0x16,
   LOAD_PC           = 0x17,
   TX_DATABLK        = 0x18,
   TX_BSL_VERSION    = 0x19,
   TX_BUF_SIZE       = 0x1A
};

class CC430Programmer
{
public:
    CC430Programmer(const QString &portName);

    ~CC430Programmer();

    int CC430_fwUpdate(const QByteArray data, const bool useRTSDTR, const bool useGPIO);

    bool parseTxtData(QByteArray &txtData) const;

    int initBSL(const bool useRTSDTR);
    int resetController(const bool useRTSDTR);
    int exitBSL(const bool useRTSDTR);
private:
    /* Used for calculating the CRC value to packet wrapper */
    static quint16 flash_crc(quint16 oldcrc, quint8 data)
    {
        quint16 x;
        x = ((oldcrc >> 8) ^data) & 0xff;
        x ^= x >> 4;
        return (oldcrc << 8) ^ (x << 12) ^ (x << 5) ^ x;
    }

    quint8 sub_send_cmd_noPayNoAddr(BSL_CoreCMD cmd);
    quint8 sub_send_cmd_noAddr(BSL_CoreCMD cmd, quint8 *data, quint16 length);
    quint8 sub_send_cmd_noPay(BSL_CoreCMD cmd, quint32 addr);
    quint8 sub_send_cmd(BSL_CoreCMD cmd, const char *data, quint32 addr, quint16 length);

    int  set_interface_attribs(int fd, int speed, int parity);
    void set_blocking(int fd, int should_block);
    void clearRts(bool set);
    void clearDtr(bool set);

//    QextSerialPort m_serialPort;
    int             fd;
    QString         port_path;
    struct termios  port_saved;
};

#endif // CC430PROGRAMMER_H
