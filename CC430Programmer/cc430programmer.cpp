#include "cc430programmer.h"

CC430Programmer::CC430Programmer(const QString &portName)
{
//#ifdef NEW_AP
//    rts_path = "/sys/class/gpio/gpio1";
//    dtr_path = "/sys/class/gpio/gpio0";
//#else
//    rts_path = "/sys/class/gpio/gpio10";
//    dtr_path = "/sys/class/gpio/gpio186";
//#endif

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
    set_blocking (fd, 0);                            // set blocking mode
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
//    tty.c_iflag &= ~IGNBRK;         // ignore break signal
//    tty.c_lflag = 0;                // no signaling chars, no echo,
                                    // no canonical processing
//    tty.c_oflag = 0;                // no remapping, no delays
    tty.c_lflag &= (~(ICANON|ECHO|ECHOE|ECHOK|ECHONL|ISIG));
    tty.c_iflag &= (~(INPCK|IGNPAR|PARMRK|ISTRIP|ICRNL|IXANY));
    tty.c_oflag &= (~OPOST);

    tty.c_cc[VMIN]  = 0;            // read doesn't block
    tty.c_cc[VTIME] = 5;            // 0.5 seconds read timeout

#ifdef _POSIX_VDISABLE  // Is a disable character available on this system?
    // Some systems allow for per-device disable-characters, so get the
    //  proper value for the configured device
    const long vdisable = fpathconf(fd, _PC_VDISABLE);
    tty.c_cc[VINTR] = vdisable;
    tty.c_cc[VQUIT] = vdisable;
    tty.c_cc[VSTART] = vdisable;
    tty.c_cc[VSTOP] = vdisable;
    tty.c_cc[VSUSP] = vdisable;
#endif //_POSIX_VDISABLE

    tty.c_cflag |= (CLOCAL | CREAD);// ignore modem controls,
                                    // enable reading
    tty.c_cflag &= ~(PARENB | PARODD);      // shut off parity
    tty.c_cflag |= parity;          // Set given parity
    tty.c_cflag &= ~CSTOPB;         // Set one stop bit
    tty.c_cflag &= ~CRTSCTS;        // Disable RTS/CTS (hardware) flow control
    tty.c_iflag &= ~(IXON | IXOFF | IXANY); // shut off xon/xoff ctrl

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

int CC430Programmer::initBSL(const bool useRTSDTR)
{
    if(useRTSDTR)
    {
        /// Clear RTS/TEST
        clearRts(true);
        usleep(TST_LOW);

        /// Clear DTR/RESET
        clearDtr(true);
        usleep(RST_DELAY);
        /// Set RTS/TEST
        clearRts(false);
        usleep(TST_PULSE_1);
        /// Clear RTS/TEST
        clearRts(true);
        usleep(TST_LOW);

        /// Set RTS/TEST
        clearRts(false);
        usleep(TST_PULSE_2 / 2);
        /// Set DTR/RESET
        clearDtr(false);
        usleep(TST_PULSE_2 / 2);
        /// Clear RTS/TEST
        clearRts(true);
        usleep(TST_LOW);
    }
    else
    {
        int retval;
#ifdef NEW_AP
        retval = system("echo out > /sys/class/gpio/gpio1/direction");
        if(retval < 0) return retval;
        retval = system("echo out > /sys/class/gpio/gpio0/direction");
        if(retval < 0) return retval;

        /// Clear RTS/TEST
        retval = system("echo 0   > /sys/class/gpio/gpio1/value");
        if(retval < 0) return retval;
        usleep(1000);

        /// Clear DTR/RESET
        retval = system("echo 0   > /sys/class/gpio/gpio0/value");
        if(retval < 0) return retval;
        usleep(RST_DELAY);
        /// Set RTS/TEST
        retval = system("echo 1   > /sys/class/gpio/gpio1/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);
        /// Clear RTS/TEST
        retval = system("echo 0   > /sys/class/gpio/gpio1/value");
        if(retval < 0) return retval;
        usleep(TST_LOW);

        /// Set RTS/TEST
        retval = system("echo 1   > /sys/class/gpio/gpio1/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_2 / 2);

        /// Set DTR/RESET
        retval = system("echo 1   > /sys/class/gpio/gpio0/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_2 / 2);
        /// Clear RTS/TEST
        retval = system("echo 0   > /sys/class/gpio/gpio1/value");
        if(retval < 0) return retval;

        retval = system("echo in  > /sys/class/gpio/gpio0/direction");
        if(retval < 0) return retval;

        retval = system("echo in  > /sys/class/gpio/gpio1/direction");
        if(retval < 0) return retval;

#else
        retval = system("echo out > /sys/class/gpio/gpio10/direction");
        if(retval < 0) return retval;
        retval = system("echo out > /sys/class/gpio/gpio186/direction");
        if(retval < 0) return retval;

        /// Clear RTS/TEST
        retval = system("echo 0   > /sys/class/gpio/gpio10/value");
        if(retval < 0) return retval;
        usleep(1000);

        /// Clear DTR/RESET
        retval = system("echo 0   > /sys/class/gpio/gpio186/value");
        if(retval < 0) return retval;
        usleep(RST_DELAY);
        /// Set RTS/TEST
        retval = system("echo 1   > /sys/class/gpio/gpio10/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);
        /// Clear RTS/TEST
        retval = system("echo 0   > /sys/class/gpio/gpio10/value");
        if(retval < 0) return retval;
        usleep(TST_LOW);

        /// Set RTS/TEST
        retval = system("echo 1   > /sys/class/gpio/gpio10/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_2 / 2);

        /// Set DTR/RESET
        retval = system("echo 1   > /sys/class/gpio/gpio186/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_2 / 2);
        /// Clear RTS/TEST
        retval = system("echo 0   > /sys/class/gpio/gpio10/value");
        if(retval < 0) return retval;

        retval = system("echo in  > /sys/class/gpio/gpio186/direction");
        if(retval < 0) return retval;

        retval = system("echo in  > /sys/class/gpio/gpio10/direction");
        if(retval < 0) return retval;
#endif
    }
    usleep(BSL_SETTLING * 1000);
    return 0;
}

int CC430Programmer::resetController(const bool useRTSDTR)
{
    if(useRTSDTR)
    {
        /// Clear DTR/RESET
        clearDtr(true);
        usleep(RST_DELAY);
        /// Set RTS/TEST
    //    setRts(false);
        /// Set DTR/RESET
        clearDtr(false);
        /// Clear RTS/TEST
    //    setRts(true);
    }
    else
    {
        int retval = 0;

#ifdef NEW_AP
        retval = system("echo out > /sys/class/gpio/gpio0/direction");
        if(retval < 0) return retval;
        usleep(RST_DELAY);
        /// Clear DTR/RESET
        retval = system("echo 0   > /sys/class/gpio/gpio0/value");
        if(retval < 0) return retval;
        /// Set DTR/RESET
        retval = system("echo 1   > /sys/class/gpio/gpio0/value");
        if(retval < 0) return retval;

        retval = system("echo in   > /sys/class/gpio/gpio0/direction");
        if(retval < 0) return retval;

#else
        retval = system("echo out   > /sys/class/gpio/gpio186/direction");
        if(retval < 0) return retval;
        usleep(RST_DELAY);
        /// Clear DTR/RESET
        retval = system("echo 0   > /sys/class/gpio/gpio186/value");
        if(retval < 0) return retval;
        /// Set DTR/RESET
        retval = system("echo 1   > /sys/class/gpio/gpio186/value");
        if(retval < 0) return retval;

        retval = system("echo in   > /sys/class/gpio/gpio186/direction");
        if(retval < 0) return retval;
#endif
    }
    return 0;
}

int CC430Programmer::exitBSL(const bool useRTSDTR)
{
    if(useRTSDTR)
    {
        /// Set DTR/RESET
        clearDtr(false);
        usleep(TST_PULSE_1);

        /// Clear RTS/TEST
        clearRts(true);
        usleep(TST_PULSE_1);

        /// Set RTS/TEST
        clearRts(false);
        usleep(TST_PULSE_1);
        /// Clear RTS/TEST
        clearRts(true);
        usleep(TST_PULSE_1);
        /// Set RTS/TEST
        clearRts(false);
        usleep(TST_PULSE_1);
        /// Clear RTS/TEST
        clearRts(true);
        usleep(TST_PULSE_1);

        /// Clear DTR/RESET
        clearDtr(true);
        usleep(TST_PULSE_1);
        /// Set DTR/RESET
        clearDtr(false);
    }
    else
    {
        int retval = 0;
#ifdef NEW_AP
        retval = system("echo out   > /sys/class/gpio/gpio0/direction");
        if(retval < 0) return retval;
        retval = system("echo out   > /sys/class/gpio/gpio1/direction");
        if(retval < 0) return retval;
        /// Set DTR/RESET
        retval = system("echo 1   > /sys/class/gpio/gpio0/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);

        /// Clear RTS/TEST
        retval = system("echo 0   > /sys/class/gpio/gpio1/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);

        /// Set RTS/TEST
        retval = system("echo 1   > /sys/class/gpio/gpio1/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);
        /// Clear RTS/TEST
        retval = system("echo 0   > /sys/class/gpio/gpio1/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);
        /// Set RTS/TEST
        retval = system("echo 1   > /sys/class/gpio/gpio1/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);
        /// Clear RTS/TEST
        retval = system("echo 0   > /sys/class/gpio/gpio1/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);

        /// Clear DTR/RESET
        retval = system("echo 0   > /sys/class/gpio/gpio0/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);
        /// Set DTR/RESET
        retval = system("echo 1   > /sys/class/gpio/gpio0/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);

        retval = system("echo in   > /sys/class/gpio/gpio0/direction");
        if(retval < 0) return retval;
        retval = system("echo in   > /sys/class/gpio/gpio1/direction");
        if(retval < 0) return retval;

#else
        retval = system("echo out   > /sys/class/gpio/gpio186/direction");
        if(retval < 0) return retval;
        retval = system("echo out   > /sys/class/gpio/gpio10/direction");
        if(retval < 0) return retval;
        /// Set DTR/RESET
        retval = system("echo 1   > /sys/class/gpio/gpio186/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);

        /// Clear RTS/TEST
        retval = system("echo 0   > /sys/class/gpio/gpio10/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);

        /// Set RTS/TEST
        retval = system("echo 1   > /sys/class/gpio/gpio10/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);
        /// Clear RTS/TEST
        retval = system("echo 0   > /sys/class/gpio/gpio10/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);
        /// Set RTS/TEST
        retval = system("echo 1   > /sys/class/gpio/gpio10/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);
        /// Clear RTS/TEST
        retval = system("echo 0   > /sys/class/gpio/gpio10/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);

        /// Clear DTR/RESET
        retval = system("echo 0   > /sys/class/gpio/gpio186/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);
        /// Set DTR/RESET
        retval = system("echo 1   > /sys/class/gpio/gpio186/value");
        if(retval < 0) return retval;
        usleep(TST_PULSE_1);

        retval = system("echo in   > /sys/class/gpio/gpio186/direction");
        if(retval < 0) return retval;
        retval = system("echo in   > /sys/class/gpio/gpio10/direction");
        if(retval < 0) return retval;
#endif
    }
    return 0;
}

int CC430Programmer::CC430_fwUpdate(const QByteArray data, const bool useRTSDTR, const bool useGPIO)
{
    quint16 cc430TargetAddr;
    quint32 bytesLeft, dataCounter = 3;
    quint8 passwd[32];
    int i;
    for(i = 0; i<32; i++)
    {
        passwd[i] = 0xFF;
    }

    /// Check start bytes
    if( (data.data()[0] != 'C') || (data.data()[1] != 'C') || (data.data()[2] != '4') )
        return -1;

    int retval = 0;

//    /// INIT BSL
//    if(useRTSDTR)
//    {
//        initBSL(true);
//    }
//    else if(useGPIO)
//    {
//        initBSL(false);
//    }

//    /// Erase program memory
//    qDebug() << "MASS_ERASE";
//    retval = sub_send_cmd_noPayNoAddr(MASS_ERASE);
//    if(retval != 0)
//    {
//        /// RESET
//        if(useRTSDTR)
//        {
//            resetController(true);
//        }
//        else if(useGPIO)
//        {
//            resetController(false);
//        }
//        return -1;
//    }

//    qDebug() << "TX_BSL_VERSION";
//    retval = sub_send_cmd_noPayNoAddr(TX_BSL_VERSION);
//    if(retval != 0)
//    {
//        /// RESET
//        if(useRTSDTR)
//        {
//            resetController(true);
//        }
//        else if(useGPIO)
//        {
//            resetController(false);
//        }
//        return -1;
//    }
//    return 0;

//    /// Send password
//    qDebug() << "RX_PASSWORD";
//    retval = sub_send_cmd_noAddr(RX_PASSWORD, passwd, 32);
//    if(retval != 0)
//    {
//        /// RESET
//        if(useRTSDTR)
//        {
//            resetController(true);
//        }
//        else if(useGPIO)
//        {
//            resetController(false);
//        }
//        return -1;
//    }

//    /// Erase info segments
//    qDebug() << "ERASE INFO D";
//    retval = sub_send_cmd_noPay(ERASE_SEGMENT, 0x1800);
//    if(retval != 0)
//    {
//        /// RESET
//        if(useRTSDTR)
//        {
//            resetController(true);
//        }
//        else if(useGPIO)
//        {
//            resetController(false);
//        }
//        return -1;
//    }
//    /// Erase info segments
//    qDebug() << "ERASE INFO C";
//    retval = sub_send_cmd_noPay(ERASE_SEGMENT, 0x1880);
//    if(retval != 0)
//    {
//        /// RESET
//        if(useRTSDTR)
//        {
//            resetController(true);
//        }
//        else if(useGPIO)
//        {
//            resetController(false);
//        }
//        return -1;
//    }
//    /// Erase info segments
//    qDebug() << "ERASE INFO B";
//    retval = sub_send_cmd_noPay(ERASE_SEGMENT, 0x1900);
//    if(retval != 0)
//    {
//        /// RESET
//        if(useRTSDTR)
//        {
//            resetController(true);
//        }
//        else if(useGPIO)
//        {
//            resetController(false);
//        }
//        return -1;
//    }
//    /// Erase info segments
//    qDebug() << "ERASE INFO A";
//    retval = sub_send_cmd_noPay(ERASE_SEGMENT, 0x1980);
//    if(retval != 0)
//    {
//        /// RESET
//        if(useRTSDTR)
//        {
//            resetController(true);
//        }
//        else if(useGPIO)
//        {
//            resetController(false);
//        }
//        return -1;
//    }

    /// Read address and length of the first data segment
    cc430TargetAddr = qFromBigEndian<quint16>((uchar*)data.data()+dataCounter);
    bytesLeft = qFromBigEndian<quint16>((uchar*)data.data()+dataCounter+2);
    dataCounter += 4;

    while(/*cc430TargetAddr != 0x0000 && */bytesLeft != 0x0000)
    {
        while(bytesLeft / BLOCK_SIZE)
        {
            i = 0;
            bytesLeft -= BLOCK_SIZE;

            /* Write data to device */
            do
            {
                qDebug() << "Writing " << BLOCK_SIZE << " bytes of data from " << dataCounter << " to flash address " << cc430TargetAddr;
                retval = 0;/*sub_send_cmd(RX_DATABLK, data.data() + dataCounter, cc430TargetAddr, BLOCK_SIZE);*/
            }
            while(retval != 0 && ++i < 10);
            if(retval != 0)
                return retval;
            cc430TargetAddr += BLOCK_SIZE;
            dataCounter     += BLOCK_SIZE;
        }
        i = 0;
        if(bytesLeft)
        {
            /* Write data to device */
            do
            {
                qDebug() << "Writing " << bytesLeft << " bytes of data from " << dataCounter << " to flash address " << cc430TargetAddr;
                retval = 0;/*sub_send_cmd(RX_DATABLK, data.data() + dataCounter, cc430TargetAddr, bytesLeft);*/
            }
            while(retval != 0 && ++i < 10);
            if(retval != 0)
                return retval;
            dataCounter    += bytesLeft;
        }

        cc430TargetAddr = qFromBigEndian<quint16>((uchar*)data.data()+dataCounter);
        bytesLeft = qFromBigEndian<quint16>((uchar*)data.data()+dataCounter+2);
        dataCounter += 4;
    }

//    sub_send_cmd_noPay(LOAD_PC, 0x8000);
//    /// RESET
//    if(useRTSDTR)
//    {
//        resetController(true);
//    }
//    else if(useGPIO)
//    {
//        resetController(false);
//    }

    return 0;
}

bool CC430Programmer::parseTxtData(QByteArray &txtData) const
{
    qDebug() << "Parsing TI text input file";
    QByteArray parsedData, temp;
//    quint32 dataLength = 0xFFFFFFFF;
    int i = 0;

    /// Remove line changes
    txtData.replace('\r', "");
    txtData.replace('\n', "");
    txtData = txtData.trimmed();
    parsedData.append("CC4");  /// Add start bytes

    /// Check ending byte
    if(txtData.right(1).data()[0] != 'q') return false;

    /// Check if there are data to write to address 0
    if(txtData.at(0) != '@')
    {
        parsedData.append((char)0);
        parsedData.append((char)0);
    }

    while(i < txtData.length() && txtData.at(i) != 'q')
    {
        if(txtData.at(i) == '@')
        {
            /// Check if this is the first segment
//            if(dataLength <= 0xFFFF)
            if(!temp.isEmpty())
            {
                /// Not the first segment, add data length & data to parsedData
                quint16 dataLength = temp.length();
                parsedData.append((quint8)(dataLength >> 8));
                parsedData.append((quint8)dataLength);
                parsedData.append(temp);
                temp.clear();
            }
            i++;
            /// Parse address
            parsedData.append(txtData.mid(i,2).toUShort(0,16));
            parsedData.append(txtData.mid(i+2,2).toUShort(0,16));
//            temp = txtData.mid(i,4);
//            address = txtData.mid(i,4).toUShort(0,16);
            i += 4;
        }
        else
        {
            /// Parse data to temp
//            i++;
            temp.append(txtData.mid(i,2).toUShort(0,16));
            i += 3;
        }
    }

    /// Add the last parsed data & length
    quint16 dataLength = temp.length();
    parsedData.append((quint8)(dataLength >> 8));
    parsedData.append((quint8)dataLength);
    parsedData.append(temp);

    /// Add end bytes
    parsedData.append((char)0);
    parsedData.append((char)0);
    parsedData.append((char)0);
    parsedData.append((char)0);

    txtData = parsedData;
    return true;
}

quint8 CC430Programmer::sub_send_cmd_noPayNoAddr(BSL_CoreCMD cmd)
{
//    QByteArray message;
    quint8 message[HDR_L + CMD_L], ret_val = 0;
    quint16 crc;
    int i = 0, bytes = 0;

    message[0] = 0x80;     /// header
    message[1] = CMD_L;    /// length lsb
    message[2] = 0;        /// length msb

    message[3] = (quint8)cmd;      /// BSL Core command

    crc = 0xFFFF;
    crc = flash_crc(crc, message[3]);

    message[4] = (quint8)crc;          /// crc lsb
    message[5] = (quint8)(crc >> 8);   /// crc msb

    qDebug() << "Data to write";
//    for(i = 0; i < (HDR_L + CMD_L); i++)
//    {
//        qDebug() << QString::number(message[i], 16);
//    }
    i=0;
    /// Send message
    do
    {
        bytes /*+*/= write(fd, message/* + bytes*/, (HDR_L + CMD_L)/* - bytes*/);
    } while(bytes < (HDR_L + CMD_L) && ++i < 100);

    /// Check if all data was written
    if(i>=100)
    {
        qDebug() << "WRITE FAIL";
        return -1;
    }

    /// Wait
//    usleep(1000 * CMD_NOPAYNOADDR);
    usleep(1000000);

    i=0;
    bytes=0;
    /// Read response
    do
    {
 //       bytes = read(fd, &ret_val, 1);
        bytes = read(fd, (char*)message, 8);
    } while(bytes == 0 && ++i < 10);
 //   bytes=read(fd, message, 7);

    /// Check if we managed to read the response
    if(i>=10)
    {
        qDebug() << "RESPONSE READ FAIL";
        return -1;
    }

    qDebug() << "Read" << bytes << "bytes";
    for(i = 0; i < bytes; i++)
    {
        qDebug() << QString::number(message[i], 16);
    }

    /// Wait
//    usleep(1000 * CMD_NOPAYNOADDR);
    usleep(1000000);
    /// Flush input buffer
    tcflush(fd, TCIFLUSH);
    return message[0];
}

quint8 CC430Programmer::sub_send_cmd_noAddr(BSL_CoreCMD cmd, quint8 *data, quint16 length)
{
   quint8 message[512 + HDR_L + CMD_L], ret_val = 0;
   quint16 m_len, crc, bytes = 0, i, j;

   /* Length is payload length + frame bytes */
   m_len = length + CMD_L;

   /* Header + length */
   message[0] = 0x80;                     // header
   message[1] = (quint8)m_len;           // length lsb
   message[2] = (quint8)(m_len >> 8);    // length msb

   /* BSL Core command */
   message[3] = (quint8)cmd;

   for(i=0; i<length; i++)
      message[4+i] = data[i];             // payload

   /* CRC */
   crc = 0xFFFF;

   for(j=0; j<length + CMD_L; j++)
      crc = flash_crc(crc, message[3 + j]);

   message[i+4] = (quint8)crc;          /// crc lsb
   message[i+5] = (quint8)(crc >> 8);   /// crc msb

   qDebug() << "Data to write";
//   for(i = 0; i < (m_len + HDR_L); i++)
//   {
//       qDebug() << QString::number(message[i], 16);
//   }

   i = 0;
   /// Send message
   do
   {
       bytes = write(fd, message/* + bytes*/, (m_len + HDR_L)/* - bytes*/);
   } while(bytes < (m_len + HDR_L) && ++i < 100);

   /// Check if all data was written
   if(i>=100)
   {
       qDebug() << "WRITE FAIL";
       return -1;
   }

   /// Wait
   usleep(1000 * CMD_NOADDR);

   i=0;
   bytes=0;
   /// Read response
   do
   {
//       bytes = read(fd, &ret_val, 1);
       bytes = read(fd, (char*)message, 8);
   } while(bytes == 0 && ++i < 10);
//   bytes=read(fd, message, 7);

   /// Check if we managed to read the response
   if(i>=10)
   {
       qDebug() << "RESPONSE READ FAIL";
       return -1;
   }

   qDebug() << "Read" << bytes << "bytes";
   for(i = 0; i < bytes; i++)
   {
       qDebug() << QString::number(message[i], 16);
   }

   /// Wait
   usleep(1000 * CMD_NOADDR);
   /// Flush input buffer
   tcflush(fd, TCIFLUSH);
   return message[0];
}

quint8 CC430Programmer::sub_send_cmd_noPay(BSL_CoreCMD cmd, quint32 addr)
{
   quint8 message[HDR_L + CMD_L + ADDR_L], ret_val = 0;
   quint16 crc, i = 0, bytes = 0;

   /* Header + length */
   message[0] = 0x80;                     // header
   message[1] = CMD_L + ADDR_L;           // length lsb
   message[2] = 0;                        // length msb

   /* BSL Core command */
   message[3] = cmd;
   message[4] = (quint8)addr;            // length lsb
   message[5] = (quint8)(addr >> 8);
   message[6] = (quint8)(addr >> 16);    // length msb

   /* CRC */
   crc = 0xFFFF;

   for(i=0; i<4; i++)
      crc = flash_crc(crc, message[3 + i]);

   message[7] = (quint8)crc;             // crc lsb
   message[8] = (quint8)(crc >> 8);      // crc msb

   qDebug() << "Data to write";
   for(i = 0; i < 9; i++)
   {
       qDebug() << QString::number(message[i], 16);
   }

   i = 0;
   /// Send message
   do
   {
       bytes = write(fd, message/* + bytes*/, (HDR_L + CMD_L + ADDR_L)/* - bytes*/);
   } while(bytes < (HDR_L + CMD_L + ADDR_L) && ++i < 100);

   /// Check if all data was written
   if(i>=100)
   {
       qDebug() << "WRITE FAIL";
       return -1;
   }

   usleep(1000000);

   i=0;
   bytes=0;
   /// Read response
   do
   {
//       bytes = read(fd, &ret_val, 1);
       bytes = read(fd, (char*)message, 9);
   } while(bytes == 0 && ++i < 20);
//   bytes=read(fd, message, 7);

   /// Check if we managed to read the response
   if(i>=10)
   {
       qDebug() << "RESPONSE READ FAIL";
       return -1;
   }

   qDebug() << "Read" << bytes << "bytes";
   for(i = 0; i < bytes; i++)
   {
       qDebug() << QString::number(message[i], 16);
   }

   /// Wait
//   usleep(1000 * CMD_NOPAY);
//   usleep(1000 * 100);
   usleep(1000000);
   /// Flush input buffer
   tcflush(fd, TCIFLUSH);
   return message[0];
}

quint8 CC430Programmer::sub_send_cmd(BSL_CoreCMD cmd, const char *data, quint32 addr, quint16 length)
{
   quint8 message[length + HDR_L + CMD_L + ADDR_L], ret_val = 0;
   quint16 m_len, crc, bytes = 0, i, j;

   /* Length is payload length + frame bytes */
   m_len = length + CMD_L + ADDR_L;

   /* Header + length */
   message[0] = 0x80;                    // header
   message[1] = (quint8)m_len;           // length lsb
   message[2] = (quint8)(m_len >> 8);    // length msb

   /* BSL Core command */
   message[3] = cmd;
   message[4] = (quint8)addr;            // length lsb
   message[5] = (quint8)(addr >> 8);
   message[6] = (quint8)(addr >> 16);    // length msb

   for(i=0; i<length; i++)
      message[7+i] = data[i];            // payload

   /* CRC */
   crc = 0xFFFF;

   for(j=0; j<length + CMD_L + ADDR_L; j++)
      crc = flash_crc(crc, message[3 + j]);

   message[i+7] = (quint8)crc;          /// crc lsb
   message[i+8] = (quint8)(crc >> 8);   /// crc msb

   qDebug() << "Data to write";
   //   for(i = 0; i < (m_len + HDR_L); i++)
   //   {
   //       qDebug() << QString::number(message[i], 16);
   //   }

   i = 0;
   /// Send message
   do
   {
       bytes = write(fd, message /*+ bytes*/, (m_len + HDR_L)/* - bytes*/);
   } while(bytes < (m_len + HDR_L) && ++i < 100);

   /// Check if all data was written
   if(i>=100)
   {
       qDebug() << "WRITE FAIL";
       return -1;
   }

   /// Wait
   usleep(1000 * CMD_FULL);

   i=0;
   bytes=0;
   /// Read response
   do
   {
//       bytes = read(fd, &ret_val, 1);
       bytes = read(fd, (char*)message, 50);
   } while(bytes == 0 && ++i < 10);
//   bytes=read(fd, message, 7);

   /// Check if we managed to read the response
   if(i>=10)
   {
       qDebug() << "RESPONSE READ FAIL";
       return -1;
   }

   qDebug() << "Read" << bytes << "bytes";
   for(i = 0; i < bytes; i++)
   {
       qDebug() << QString::number(message[i], 16);
   }
//   /// Read response byte
//   ret_val = message[4];

   /// Wait
   usleep(1000 * CMD_FULL);
   /// Flush input buffer
   tcflush(fd, TCIFLUSH);
   return message[0];
}

/*!
Sets DTR line to the requested state (high by default).  This function will have no effect if
the port associated with the class is not currently open.
*/
void CC430Programmer::clearDtr(bool set)
{
    int status;
    ioctl(fd, TIOCMGET, &status);
    if (set) {
        status|=TIOCM_DTR;
    }
    else {
        status&=~TIOCM_DTR;
    }
    ioctl(fd, TIOCMSET, &status);
}

/*!
Sets RTS line to the requested state (high by default).  This function will have no effect if
the port associated with the class is not currently open.
*/
void CC430Programmer::clearRts(bool set)
{
    int status;
    ioctl(fd, TIOCMGET, &status);
    if (set) {
        status|=TIOCM_RTS;
    }
    else {
        status&=~TIOCM_RTS;
    }
    ioctl(fd, TIOCMSET, &status);
}
