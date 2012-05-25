#-------------------------------------------------
#
# Project created by QtCreator 2011-12-16T12:44:49
#
#-------------------------------------------------

QT       += core \
            dbus

TARGET = Client
CONFIG   += console
##CONFIG   -= app_bundle

TEMPLATE = app

CONFIG(debug, debug|release) {
    LIBS  += -lqextserialportd
} else {
    LIBS  += -lqextserialport
}

INCLUDEPATH += ../Common/ \
               ../MPipeMessage/ \
               ../CRC16

SOURCES +=  main.cpp \
            mpipe.cpp \
            dash7server.cpp \
            dash7client.cpp \
            sync.cpp \
            ../CRC16/crc16.cpp \
            #Message classes
            ../MPipeMessage/mpipemessage.cpp\
            ../MPipeMessage/filesystemmessages.cpp\
            ../MPipeMessage/queryapimessages.cpp\
            ../MPipeMessage/responsemessages.cpp\
            ../MPipeMessage/systemapimessages.cpp \
            ../MPipeMessage/agaidiapimessages.cpp \
    dash7serveradaptor.cpp \
    dash7clientadaptor.cpp \
    basiccommunication.cpp \
    basiccommunicationadaptor.cpp \
    displaydeviceadaptor.cpp \
    displaydevice.cpp \
    dash7endpoint.cpp \
    logger.cpp \
    dash7endpointadaptor.cpp

HEADERS += mpipe.h \
           dash7server.h \
           ../Common/common.h \
    dash7client.h \
    sync.h \
    dash7serveradaptor.h \
    dash7clientadaptor.h \
    basiccommunicationadaptor.h \
    basiccommunication.h \
    displaydevice.h \
    displaydeviceadaptor.h \
    dash7endpoint.h \
    logger.h \
    dash7endpointadaptor.h
