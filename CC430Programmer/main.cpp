#include <QByteArray>
#include <QFile>
#include <QDebug>
#include <cstdio>
#include "cc430programmer.h"
#include "argtable2.h"

struct arg_end  *end1, *end2, *end3;
struct arg_file *filename, *serialport;
struct arg_lit  *embedded, *desktop;

int main(int argc, char *argv[])
{
    QFile test("args");
    test.open(QIODevice::WriteOnly);
    QByteArray args;
    for(int i = 1; i < argc; i++)
    {
        args.append(argv[i]);
    }
    test.write("Command line parameters:");
    test.write(args);
    test.flush();
    test.close();

    QByteArray fileData;
    QString sportName;
    QFile file;
    bool useGPIO = false;
    bool useRTSDTR = false;

    filename = arg_file0("fF", "file", "<file>", "Name of the CC430 firmware file");
    serialport = arg_file0("sS", "serialport", "<serialport>", "Name of the serial port");
    embedded = arg_lit1("eE", "embedded", "Use GPIO pins for RESET/TEST");
    desktop  = arg_lit1("dD", "desktop",  "Use DTR/RTS pins for RESET/TEST");
    end1 = arg_end(20);
    end2 = arg_end(20);
    end3 = arg_end(20);

    void *argtable1[] = {filename, serialport, embedded, end1};
    void *argtable2[] = {filename, serialport, desktop, end2};
    void *argtable3[] = {filename, serialport, end3};

    /// Parse arguments
    int nerrors1 = arg_parse(argc,argv,argtable1);
    int nerrors2 = arg_parse(argc,argv,argtable2);
    int nerrors3 = arg_parse(argc,argv,argtable3);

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
            sportName = "/dev/ttyUSB0";
        }
    }
    else
    {
        /// Use default
        sportName = "/dev/ttyUSB0";
    }

    /// Check which command was called (if any)
    if (nerrors1==0)        /// GPIO
    {
        useGPIO = true;
    }
    else if(nerrors2 == 0)  /// DTR/RTS
    {
        useRTSDTR = true;
    }
    else if(nerrors3 == 0)  /// Don't run init&reset
    {
        /// Nothing to do here!
    }
    else
    {
        /// We _should_ actually never get here, because if nerrors1 & 2 are not 0 then nerrors3 should be 0?
        arg_print_errors(stdout, end1, "CC430Programmer");
        arg_print_errors(stdout, end2, "CC430Programmer");
        arg_print_errors(stdout, end3, "CC430Programmer");
        return -1;
    }

    if(!file.open(QIODevice::ReadOnly))
    {
        qDebug() << "ERROR. Failed to open the new CC430 firmware file!" << file.fileName();
        return -1;
    }
    fileData = file.readAll();
    CC430Programmer prog(sportName);
    prog.parseTxtData(fileData);
    return prog.CC430_fwUpdate(fileData, useRTSDTR, useGPIO);
//    {
//        qDebug() << "ERROR. Failed to write the new CC430 firmware to device!";
//        return -1;
//    }
}
