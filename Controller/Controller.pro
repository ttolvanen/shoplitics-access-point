#-------------------------------------------------
#
# Project created by QtCreator 2011-12-16T15:11:06
#
#-------------------------------------------------

QT       += core \
#            dbus \
            network

#QT       -= gui

TARGET    = Controller
CONFIG   += console
CONFIG   -= app_bundle

TEMPLATE  = app

INCLUDEPATH += ../Common/ \
               ../MPipeMessage/ \
               ../CRC16 \
               ../Client \
               ../NMEAReader \
               controller_logic \
               ../../qextserialport/src
linux-arm-angstrom-gnueabi-g++ {
INCLUDEPATH += /home/agaidi/Code/qjson-master/src
} else {
#Use unix:embedded:INCLUDEPATH here instead of the above check?
unix:INCLUDEPATH  += /usr/include/qjson/
win32:INCLUDEPATH += ../../qjson-0.7.1/src/
}

SOURCES  += main.cpp \
    lzg/version.c \
    lzg/encode.c \
    lzg/decode.c \
    lzg/checksum.c \
    lzg/datacompressor.cpp \
    ../CRC16/crc16.cpp \
    #Message classes
    ../MPipeMessage/mpipemessage.cpp \
    ../MPipeMessage/filesystemmessages.cpp \
    ../MPipeMessage/queryapimessages.cpp \
    ../MPipeMessage/responsemessages.cpp \
    ../MPipeMessage/systemapimessages.cpp \ 
    ../MPipeMessage/agaidiapimessages.cpp \
    ../MPipeMessage/loggermessages.cpp \
    backendrestconnection.cpp \
    actions/action.cpp \
    tag.cpp \
    controllercore.cpp \
    actions/contentactions.cpp \
    controller_logic/sc1/sc1_core.cpp \
    controller_logic/sc1/contentlist.cpp \
    controller_logic/es/es_core.cpp \
    controller_logic/sc1/dash7communicationstatemachine.cpp \
    controller_logic/sc1/applicationstatemachine.cpp \
    controller_logic/sc1/outdateddevices.cpp \
    controller_logic/sc1/newcontenttransitions.cpp \
    controller_logic/p2d/p2d_core.cpp \
    controller_logic/sc1/temporarycontentlist.cpp \
    actions/beaconactions.cpp \
    controller_logic/p2d/beeper.cpp \
    controller_logic/rtls/rtlscore.cpp \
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
    actions/action.h \
    tag.h \
    controller_conf.h \
    controllercore.h \
    actions/contentactions.h \
    controller_logic/sc1/sc1_core.h \
    controller_logic/sc1/contentlist.h \
    controller_logic/es/es_core.h \
    controller_logic/sc1/dash7communicationstatemachine.h \
    controller_logic/sc1/applicationstatemachine.h \
    controller_logic/sc1/outdateddevices.h \
    controller_logic/sc1/newcontenttransitions.h \
    controller_logic/p2d/p2d_core.h \
    controller_logic/sc1/temporarycontentlist.h \
    actions/beaconactions.h \
    controller_logic/p2d/beeper.h \
    controller_logic/rtls/rtlscore.h \
    actions/clientaction.h \
    actions/isfbaction.h \
    actions/firmwareactions.h \
    actions/resettagaction.h \
    actions/apactions.h \
    actions/vpnaction.h \
    actions/beaconrssimeasurementaction.h

unix:LIBS  += -lqjson
win32:LIBS += -L../../qjson-0.7.1/build/lib/ -lqjson
unix:LIBS  += -L../Client -lClient
#unix:embedded {
unix:LIBS  += -L../NMEAReader -lNMEAReader
#}

CONFIG(debug, debug|release) {
    win32:LIBS += -L../Client/debug -lClient
    win32:LIBS += -L../NMEAReader/debug -lNMEAReader
    win32:LIBS += -L../../qextserialport-build-desktop/src/build -lqextserialportd
    unix:LIBS  += -lqextserialportd
} else {
    win32:LIBS += -L../Client/release -lClient
    win32:LIBS += -L../NMEAReader/debu/ -lNMEAReader
    win32:LIBS += -L../../qextserialport-build-desktop/src/build -lqextserialport
    unix:LIBS  += -lqextserialport
}
