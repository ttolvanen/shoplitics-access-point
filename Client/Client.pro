#-------------------------------------------------
#
# Project created by QtCreator 2011-12-16T12:44:49
#
# This is a library that is used to communicate
# with the D7Client via the serial port.
# It has different abstraction layers but atm.
# only BasicCommunication, D7Server & D7Client are
# used (in which BasicComm & D7Server are on a higher
# level than D7Client).
#
# The library is a bit clumsy
# in several ways because first of all it was
# designed to be used over the dbus and secondly
# it was designed to be used in a "top down" way
# where the "Controller" software would command
# the gateway to do stuff, but in the end it was
# decided to be done the opposite way where the
# gateway works independently and only reports
# stuff to the "Controller"
#
#-------------------------------------------------

QT       += core
QT       -= gui

TARGET = Client
CONFIG += staticlib
CONFIG   -= app_bundle

TEMPLATE = lib

INCLUDEPATH += ../Common/ \
               ../MPipeMessage/ \
               ../CRC
win32 {
INCLUDEPATH += ../../qextserialport/src
}

SOURCES +=  \
            mpipe.cpp \
            dash7server.cpp \
            dash7client.cpp \
            ../CRC/crc16.cpp \
            #Message classes
            ../MPipeMessage/mpipemessage.cpp\
            ../MPipeMessage/filesystemmessages.cpp\
            ../MPipeMessage/queryapimessages.cpp\
            ../MPipeMessage/responsemessages.cpp\
            ../MPipeMessage/systemapimessages.cpp \
            ../MPipeMessage/agaidiapimessages.cpp \
    basiccommunication.cpp \
    displaydevice.cpp \
    dash7endpoint.cpp \
    logger.cpp

HEADERS += mpipe.h \
           dash7server.h \
           ../Common/common.h \
    dash7client.h \
    basiccommunication.h \
    displaydevice.h \
    dash7endpoint.h \
    logger.h
