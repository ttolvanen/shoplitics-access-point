#-------------------------------------------------
#
# Project created by QtCreator 2011-12-16T15:11:06
#
#-------------------------------------------------

QT       += core \
            dbus

#QT       -= gui

TARGET    = CmdLineController
CONFIG   += console
CONFIG   -= app_bundle

TEMPLATE  = app

INCLUDEPATH += ../Common/ \
               ../MPipeMessage/ \
               ../CRC16 \
               ../Controller/dbus_interfaces \
               ../Controller/lzg

SOURCES  += main.cpp \
    ../Controller/lzg/version.c \
    ../Controller/lzg/encode.c \
    ../Controller/lzg/decode.c \
    ../Controller/lzg/checksum.c \
    ../Controller/lzg/datacompressor.cpp \
    retvalclass.cpp \
    ../Controller/dbus_interfaces/basiccommunicationinterface.cpp \
    ../Controller/dbus_interfaces/dash7clientinterface.cpp \
    ../Controller/dbus_interfaces/dash7serverinterface.cpp \
    ../Controller/dbus_interfaces/dash7endpointinterface.cpp \
    ../Controller/dbus_interfaces/displaydeviceinterface.cpp \
    ../CRC16/crc16.cpp \
    #Message classes
    ../MPipeMessage/mpipemessage.cpp \
    ../MPipeMessage/filesystemmessages.cpp \
    ../MPipeMessage/queryapimessages.cpp \
    ../MPipeMessage/responsemessages.cpp \
    ../MPipeMessage/systemapimessages.cpp \
    ../MPipeMessage/agaidiapimessages.cpp

HEADERS  += \
            common.h \
#
    ../Controller/dbus_interfaces/basiccommunicationinterface.h \
    ../Controller/dbus_interfaces/dash7clientinterface.h \
    ../Controller/dbus_interfaces/dash7serverinterface.h \
    ../Controller/dbus_interfaces/dash7endpointinterface.h \
    ../Controller/dbus_interfaces/displaydeviceinterface.h \
#
    ../Controller/lzg/lzg.h \
    ../Controller/lzg/internal.h \
    ../Controller/lzg/datacompressor.h \
    retvalclass.h


LIBS  += -largtable2
