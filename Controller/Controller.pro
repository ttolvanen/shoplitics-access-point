#-------------------------------------------------
#
# Project created by QtCreator 2011-12-16T15:11:06
#
# This project contains the main business logic
# of the AP software. The type of the Controller
# software that is compiled can be selected by
# by commenting/uncommenting the different core
# types listed below in this file AND in the
# controller_conf.h file. (TODO This should be
# done in a single place in the future)
#
#-------------------------------------------------

QT       += core \
            network

QT       -= gui

TARGET    = Controller
CONFIG   += console
CONFIG   -= app_bundle

#CONFIG   += core_sc1
#CONFIG   += core_sc2
#CONFIG   += core_es
#CONFIG   += core_p2d
CONFIG   += core_rtls

TEMPLATE  = app

INCLUDEPATH += ../Common/ \
               ../MPipeMessage/ \
               ../CRC \
               ../Client \
               ../NMEAReader \
               controller_logic \
               ../../qextserialport/src


linux-arm-angstrom-gnueabi-g++ {
    unix:INCLUDEPATH += /home/agaidi/Code/qjson-master/src
    unix:INCLUDEPATH += ../ModemStatusReader
} else {
    unix:INCLUDEPATH += /usr/include/qjson/
}
unix:INCLUDEPATH  += ../UI
win32:INCLUDEPATH += ../../qjson-0.7.1/src/

SOURCES  += main.cpp \
    lzg/version.c \
    lzg/encode.c \
    lzg/decode.c \
    lzg/checksum.c \
    lzg/datacompressor.cpp \
    ../CRC/crc16.cpp \
    #Message classes
    ../MPipeMessage/mpipemessage.cpp \
    ../MPipeMessage/filesystemmessages.cpp \
    ../MPipeMessage/queryapimessages.cpp \
    ../MPipeMessage/responsemessages.cpp \
    ../MPipeMessage/systemapimessages.cpp \ 
    ../MPipeMessage/agaidiapimessages.cpp \
    ../MPipeMessage/loggermessages.cpp \
    backendrestconnection.cpp \
    requestcache.cpp \
    actions/action.cpp \
    tag.cpp \
    controllercore.cpp \
    actions/contentactions.cpp
core_sc1 {
SOURCES  += controller_logic/sc1/sc1_core.cpp \
    controller_logic/sc1/contentlist.cpp \
    controller_logic/sc1/dash7communicationstatemachine.cpp \
    controller_logic/sc1/applicationstatemachine.cpp \
    controller_logic/sc1/outdateddevices.cpp \
    controller_logic/sc1/newcontenttransitions.cpp \
    controller_logic/sc1/temporarycontentlist.cpp
}
core_sc2{}
core_es {
SOURCES  += controller_logic/es/es_core.cpp
}
core_p2d {
SOURCES  += controller_logic/p2d/p2d_core.cpp \
    controller_logic/p2d/beeper.cpp
}
core_rtls {
SOURCES  += controller_logic/rtls/rtlscore.cpp
}
SOURCES  += actions/beaconactions.cpp \
    actions/clientaction.cpp \
    actions/isfbaction.cpp \
    actions/firmwareactions.cpp \
    actions/resettagaction.cpp \
    actions/apactions.cpp \
    actions/vpnaction.cpp \
    actions/beaconrssimeasurementaction.cpp

HEADERS  += \
            ../Common/common.h \
    lzg/lzg.h \
    lzg/internal.h \
    lzg/datacompressor.h \
    backendrestconnection.h \
    requestcache.h \
    actions/action.h \
    tag.h \
    controller_conf.h \
    controllercore.h \
    actions/contentactions.h
core_sc1 {
HEADERS  += controller_logic/sc1/sc1_core.h \
    controller_logic/sc1/contentlist.h \
    controller_logic/sc1/dash7communicationstatemachine.h \
    controller_logic/sc1/applicationstatemachine.h \
    controller_logic/sc1/outdateddevices.h \
    controller_logic/sc1/newcontenttransitions.h \
    controller_logic/sc1/temporarycontentlist.h
}
core_sc1 {}
core_es {
HEADERS  += controller_logic/es/es_core.h
}
core_p2d {
HEADERS  += controller_logic/p2d/p2d_core.h \
    controller_logic/p2d/beeper.h
}
core_rtls {
HEADERS  += controller_logic/rtls/rtlscore.h
}
HEADERS  += actions/beaconactions.h \
    actions/clientaction.h \
    actions/isfbaction.h \
    actions/firmwareactions.h \
    actions/resettagaction.h \
    actions/apactions.h \
    actions/vpnaction.h \
    actions/beaconrssimeasurementaction.h

unix:LIBS  += -lqjson
win32:LIBS += -L../../qjson-0.7.1/build/lib/ -lqjson
unix:LIBS  += -L../Client -lClient \
              -L../UI -lUI


linux-arm-angstrom-gnueabi-g++ {
    unix:LIBS += -L../ModemStatusReader -lModemStatusReader
    core_p2d {
    unix:LIBS  += -L../NMEAReader -lNMEAReader
    }
}

unix:LIBS += -lncursesw

CONFIG(debug, debug|release) {
    win32:LIBS += -L../Client/debug -lClient
core_p2d {
    win32:LIBS += -L../NMEAReader/debug -lNMEAReader
}
    win32:LIBS += -L../../qextserialport-build-desktop/src/build -lqextserialportd
    unix:LIBS  += -lqextserialportd
} else {
    win32:LIBS += -L../Client/release -lClient
core_p2d {
    win32:LIBS += -L../NMEAReader/debug/ -lNMEAReader
}
    win32:LIBS += -L../../qextserialport-build-desktop/src/build -lqextserialport
    unix:LIBS  += -lqextserialport
}
