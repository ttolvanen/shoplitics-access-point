#include "cc430programmer.h"

CC430Programmer::CC430Programmer(const QString &portName)
{
    /// Open serial port
    port_path = portName;
    fd = open(port_path.toAscii().data(), (O_RDWR | O_NOCTTY | O_SYNC));
    if (fd == -1)
    {
        qFatal("ERROR. Unable to open serial port");
//        return -1;
    }

//    /// Check if the port is a TTY port, which is expected
//    if (isatty(port_fd) == 0)
//    {
//        qFatal("ERROR. Opened file is not a valid TTY");
////        return -2;
//    }

    set_interface_attribs (fd, B9600, PARENB);  // set speed to 115,200 bps, even parity
    set_blocking (fd, 1);                            // set blocking mode
}

CC430Programmer::~CC430Programmer()
{
    close(fd);
}

int CC430Programmer::set_interface_attribs(int fd, int speed, int parity)
{
    struct termios tty;
    memset (&tty, 0, sizeof tty);
    if (tcgetattr (fd, &tty) != 0)
    {
//            error_message ("error %d from tcgetattr", errno);
        qFatal("error from tcgetattr");
        return -1;
    }

    cfsetospeed (&tty, speed);
    cfsetispeed (&tty, speed);

    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;     // 8-bit chars
    // disable IGNBRK for mismatched speed tests; otherwise receive break
    // as \000 chars
    tty.c_iflag &= ~IGNBRK;         // ignore break signal
    tty.c_lflag = 0;                // no signaling chars, no echo,
                                    // no canonical processing
    tty.c_oflag = 0;                // no remapping, no delays
    tty.c_cc[VMIN]  = 0;            // read doesn't block
    tty.c_cc[VTIME] = 5;            // 0.5 seconds read timeout

    tty.c_iflag &= ~(IXON | IXOFF | IXANY); // shut off xon/xoff ctrl

    tty.c_cflag |= (CLOCAL | CREAD);// ignore modem controls,
                                    // enable reading
    tty.c_cflag &= ~(PARENB | PARODD);      // shut off parity
    tty.c_cflag |= parity;
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CRTSCTS;

    if (tcsetattr (fd, TCSANOW, &tty) != 0)
    {
//            error_message ("error %d from tcsetattr", errno);
            qFatal("error from tcsetattr");
            return -1;
    }
    return 0;
}

void CC430Programmer::set_blocking(int fd, int should_block)
{
    struct termios tty;
    memset (&tty, 0, sizeof tty);
    if (tcgetattr (fd, &tty) != 0)
    {
//        error_message ("error %d from tggetattr", errno);
        qFatal("error from tggetattr");
        return;
    }

    tty.c_cc[VMIN]  = should_block ? 1 : 0;
    tty.c_cc[VTIME] = 5;            // 0.5 seconds read timeout

    if (tcsetattr (fd, TCSANOW, &tty) != 0)
        qFatal("error setting term attributes");
//        error_message ("error %d setting term attributes", errno);
}

int CC430Programmer::CC430_fwUpdate(const QByteArray data)
{
    quint16 cc430TargetAddr;
    quint32 bytesLeft, dataCounter = 3;
    quint8 passwd[32];
    for(int i = 0; i<32; i++)
    {
        passwd[i] = 0xFF;
    }

    /// Check start bytes
    if( (data.data()[0] != 'C') || (data.data()[1] != 'C') || (data.data()[2] != '4') )
        return -1;

    int retval = 0;

    /// INIT BSL
    /// @todo Call bash script

    /// Erase program memory
    retval = sub_send_cmd_noPayNoAddr(MASS_ERASE);
    if(retval != 0) return -1;

    /// Send password
    retval = sub_send_cmd_noAddr(RX_PASSWORD, passwd, 32);
    if(retval != 0) return -1;

    /// Read address and length of the first data segment
    cc430TargetAddr = qFromBigEndian<quint16>(data.data()[dataCounter]);
    bytesLeft = qFromBigEndian<quint16>(data.data()[dataCounter+2]);
    dataCounter += 4;

    while(cc430TargetAddr != 0x0000 && bytesLeft != 0x0000)
    {
        while(bytesLeft / BLOCK_SIZE)
        {
            bytesLeft -= BLOCK_SIZE;

            /* Write data to flash */
            sub_send_cmd(RX_DATABLK, data.data() + dataCounter, cc430TargetAddr, BLOCK_SIZE);
            cc430TargetAddr += BLOCK_SIZE;
            dataCounter    += BLOCK_SIZE;
        }
        if(bytesLeft)
        {
            /* Write data to flash */
            sub_send_cmd(RX_DATABLK, data.data() + dataCounter, cc430TargetAddr, bytesLeft);
            dataCounter    += bytesLeft;
        }

        cc430TargetAddr = qFromBigEndian<quint16>(data.data()[dataCounter]);
        bytesLeft = qFromBigEndian<quint16>(data.data()[dataCounter+2]);
        dataCounter += 4;
    }

    /// RESET
    /// @todo Call bash script

    return 0;
}

quint8 CC430Programmer::sub_send_cmd_noPayNoAddr(BSL_CoreCMD cmd)
{
//    QByteArray message;
    quint8 message[HDR_L + CMD_L], ret_val;
    quint16 crc, bytes = 0, i = 0;

    message[0] = 0x80;     /// header
    message[1] = CMD_L;    /// length lsb
    message[2] = 0;        /// length msb

    message[3] = (quint8)cmd;      /// BSL Core command

    crc = 0xFFFF;
    crc = flash_crc(crc, message[3]);

    message[4] = (quint8)(crc >> 8);   /// crc lsb
    message[5] = (quint8)crc;          /// crc msb

    /// Send message
    do
    {
        bytes += write(fd, message + bytes, (HDR_L + CMD_L) - bytes);
    } while(bytes < (HDR_L + CMD_L) && ++i < 100);

    /// Check if all data was written
    if(i<100) return -1;

    /// Read response
    read(fd, &ret_val, 1);

    /// Wait
    usleep(1000 * CMD_NOPAYNOADDR);

    return ret_val;
}

quint8 CC430Programmer::sub_send_cmd_noAddr(BSL_CoreCMD cmd, quint8 *data, quint16 length)
{
   quint8 message[512 + HDR_L + CMD_L], ret_val;
   quint16 m_len, crc, bytes = 0, i, j;

   /* Length is payload length + frame bytes */
   m_len = length + CMD_L;

   /* Header + length */
   message[0] = 0x80;                     // header
   message[1] = (quint8)(m_len >> 8);    // length lsb
   message[2] = (quint8)m_len;           // length msb

   /* BSL Core command */
   message[3] = (quint8)cmd;

   for(i=0; i<length; i++)
      message[4+i] = data[i];             // payload

   /* CRC */
   crc = 0xFFFF;

   for(j=0; j<length + CMD_L; j++)
      crc = flash_crc(crc, message[3 + j]);

   message[i+4] = (quint8)(crc >> 8);    // crc lsb
   message[i+5] = (quint8)crc;           // crc msb

   /// Send message
   do
   {
       bytes += write(fd, message + bytes, (m_len + HDR_L) - bytes);
   } while(bytes < (m_len + HDR_L) && ++i < 100);

   /// Read response
   read(fd, &ret_val, 1);

   /// Wait
   usleep(1000 * CMD_NOADDR);

   return ret_val;
}

quint8 CC430Programmer::sub_send_cmd(BSL_CoreCMD cmd, const char *data, quint32 addr, quint16 length)
{
   quint8 message[512 + HDR_L + CMD_L + ADDR_L], ret_val;
   quint16 m_len, crc, bytes = 0, i, j;

   /* Length is payload length + frame bytes */
   m_len = length + CMD_L + ADDR_L;

   /* Header + length */
   message[0] = 0x80;                     // header
   message[1] = (quint8)(m_len >> 8);     // length lsb
   message[2] = (quint8)m_len;            // length msb

   /* BSL Core command */
   message[3] = cmd;
   message[4] = (quint8)(addr >> 16);    // length lsb
   message[5] = (quint8)(addr >> 8);
   message[6] = (quint8)addr;            // length msb

   for(i=0; i<length; i++)
      message[7+i] = data[i];             // payload

   /* CRC */
   crc = 0xFFFF;

   for(j=0; j<length + CMD_L + ADDR_L; j++)
      crc = flash_crc(crc, message[3 + j]);

   message[i+7] = (quint8)(crc >> 8);    // crc lsb
   message[i+8] = (quint8)crc;           // crc msb

   /// Send message
   do
   {
       bytes += write(fd, message + bytes, (m_len + HDR_L) - bytes);
   } while(bytes < (m_len + HDR_L) && ++i < 100);

   /// Read response
   read(fd, &ret_val, 1);

   /// Wait
   usleep(1000 * CMD_FULL);

   return ret_val;
}
