#include <QByteArray>
#include <QFile>
#include <QDebug>
#include <cstdio>
#include "cc430programmer.h"
#include "/usr/include/argtable2.h"

struct arg_end  *end1, *end2, *end3, *end4, *end5;
struct arg_file *filename, *serialport;
struct arg_lit  *embedded, *desktop, *init, *rst, *txt;

int main(int argc, char *argv[])
{
    QByteArray fileData;
    QString sportName;
    QFile file;
    bool useGPIO = false;
    bool useRTSDTR = false;

    filename = arg_file0("fF", "file", "<file>", "Name of the CC430 firmware file");
    serialport = arg_file0("sS", "serialport", "<serialport>", "Name of the serial port");
    embedded = arg_lit1("eE", "embedded", "Use GPIO pins for RESET/TEST");
    desktop  = arg_lit1("dD", "desktop",  "Use DTR/RTS pins for RESET/TEST");
    init     = arg_lit0("iI", "init", "Just run the BSL init cycle");
    rst      = arg_lit0("rR", "reset", "Just run the reset cycle");
    txt      = arg_lit0("tT", "text", "Input file is in TI text format");
    end1 = arg_end(20);
    end2 = arg_end(20);
    end3 = arg_end(20);
    end4 = arg_end(20);
    end5 = arg_end(20);

    void *argtable1[] = {filename, txt, serialport, embedded, init, end1};
    void *argtable2[] = {filename, txt, serialport, embedded, rst, end2};
    void *argtable3[] = {filename, txt, serialport, desktop, init, end3};
    void *argtable4[] = {filename, txt, serialport, desktop, rst, end4};
    void *argtable5[] = {filename, txt, serialport, end5};

    /// Parse arguments
    int nerrors1 = arg_parse(argc,argv,argtable1);
    int nerrors2 = arg_parse(argc,argv,argtable2);
    int nerrors3 = arg_parse(argc,argv,argtable3);
    int nerrors4 = arg_parse(argc,argv,argtable4);
    int nerrors5 = arg_parse(argc,argv,argtable5);

    /// Check the common variables (file & serialport name)
    if(filename->count > 0)
    {
        file.setFileName(filename->filename[0]);
        /// Check if there actually was a filename (should be if we got here?)
        if(file.fileName().isEmpty())
        {
            /// Use default
            file.setFileName("CC430FW");
        }
    }
    else
    {
        /// Use default
        file.setFileName("CC430FW");
    }

    if(serialport->count > 0)
    {
        sportName = QString::fromAscii(serialport->filename[0]);
        if(sportName.isEmpty())
        {
            /// Use default
#ifdef NEW_AP
            sportName = "/dev/ttySP1";
#else
            sportName = "/dev/ttyO0";
#endif
        }
    }
    else
    {
        /// Use default
#ifdef NEW_AP
            sportName = "/dev/ttySP1";
#else
            sportName = "/dev/ttyO0";
#endif
    }

    CC430Programmer prog(sportName);

    /// Check which command was called (if any)
    if (nerrors1==0 || nerrors2==0)        /// GPIO
    {
        useGPIO = true;
        if(init->count > 0)
        {
            /// Just run the init
            return prog.initBSL(false);
        }
        else if(rst->count > 0)
        {
            /// Just run reset
            return prog.resetController(false);
        }
    }
    else if(nerrors3==0 || nerrors4==0)  /// DTR/RTS
    {
        useRTSDTR = true;
        if(init->count > 0)
        {
            /// Just run the init
            return prog.initBSL(true);
        }
        else if(rst->count > 0)
        {
            /// Just run reset
            return prog.resetController(true);
        }
    }
    else if(nerrors5 == 0)  /// Don't run init&reset
    {
        /// Nothing to do here!
    }
    else
    {
        /// We _should_ actually never get here, because if nerrors1 & 2 are not 0 then nerrors3 should be 0?
        arg_print_errors(stdout, end1, "CC430Programmer");
        arg_print_errors(stdout, end2, "CC430Programmer");
        arg_print_errors(stdout, end3, "CC430Programmer");
        arg_print_errors(stdout, end4, "CC430Programmer");
        arg_print_errors(stdout, end5, "CC430Programmer");
        return -1;
    }

    if(!file.open(QIODevice::ReadOnly))
    {
        qDebug() << "ERROR. Failed to open the new CC430 firmware file!" << file.fileName();
        return -1;
    }
    fileData = file.readAll();

    /// Check if the input file is supposed to be in TI text format or not
    if(txt->count > 0)
    {
        if(!prog.parseTxtData(fileData))
        {
            return -1;
        }
    }
//    QString temp;
//    for (int i = 0; i < fileData.count(); ++i)
//    {
//        temp.append("0x" + QString::number(fileData.data()[i], 16).toUpper() + " ");
//    }
//    qDebug() << temp;
    int retval = prog.CC430_fwUpdate(fileData, useRTSDTR, useGPIO);

    prog.exitBSL(useRTSDTR);
//    if(useGPIO)
//    {
//        system("echo in > /sys/class/gpio/gpio1/direction");
//        system("echo in > /sys/class/gpio/gpio0/direction");
//    }
    return retval;
//    {
//        qDebug() << "ERROR. Failed to write the new CC430 firmware to device!";
//        return -1;
//    }
}
