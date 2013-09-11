#-------------------------------------------------
#
# Project created by QtCreator 2011-12-16T12:44:49
#
#-------------------------------------------------

QT       += core
QT       -= gui
#            dbus

TARGET = Client
CONFIG += staticlib
#CONFIG   += console
CONFIG   -= app_bundle

#TEMPLATE = app
TEMPLATE = lib

#CONFIG(debug, debug|release) {
#    LIBS  += -L/home/mnordstr/Code/roinaa/qt/qextserialport-build-desktop/src/build -lqextserialportd
#} else {
#    LIBS  += -lqextserialport
#}

INCLUDEPATH += ../Common/ \
               ../MPipeMessage/ \
               ../CRC16
win32 {
INCLUDEPATH += ../../../qextserialport/src
}

SOURCES +=  \
            mpipe.cpp \
            dash7server.cpp \
            dash7client.cpp \
            ../CRC16/crc16.cpp \
            #Message classes
            ../MPipeMessage/mpipemessage.cpp\
            ../MPipeMessage/filesystemmessages.cpp\
            ../MPipeMessage/queryapimessages.cpp\
            ../MPipeMessage/responsemessages.cpp\
            ../MPipeMessage/systemapimessages.cpp \
            ../MPipeMessage/agaidiapimessages.cpp \
    basiccommunication.cpp \
    basiccommunicationadaptor.cpp \
    displaydevice.cpp \
    dash7endpoint.cpp \
    logger.cpp

HEADERS += mpipe.h \
           dash7server.h \
           ../Common/common.h \
    dash7client.h \
    basiccommunicationadaptor.h \
    basiccommunication.h \
    displaydevice.h \
    dash7endpoint.h \
    logger.h
