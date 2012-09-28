#-------------------------------------------------
#
# Project created by QtCreator 2011-12-16T15:11:06
#
#-------------------------------------------------

QT       += core \
            dbus \
            network

#QT       -= gui

TARGET    = Controller
CONFIG   += console
CONFIG   -= app_bundle

TEMPLATE  = app

INCLUDEPATH += ../Common/ \
               ../MPipeMessage/ \
               ../CRC16 \
               /usr/include/qjson/ \
               dbus_interfaces/ \
               controller_logic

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
    backendrestconnection.cpp \
    actions/action.cpp \
#    backendcommunicationhandler.cpp \
    tag.cpp \
    dbus_interfaces/displaydeviceinterface.cpp \
    dbus_interfaces/dash7serverinterface.cpp \
    dbus_interfaces/dash7endpointinterface.cpp \
    dbus_interfaces/dash7clientinterface.cpp \
    dbus_interfaces/basiccommunicationinterface.cpp \
    controllercore.cpp \
    actions/contentactions.cpp \
    controller_logic/sc1/sc1_core.cpp \
    controller_logic/sc1/contentlist.cpp \
    controller_logic/es/es_core.cpp \
    controller_logic/sc1/dash7communicationstatemachine.cpp \
    controller_logic/sc1/applicationstatemachine.cpp \
    controller_logic/sc1/outdateddevices.cpp \
    controller_logic/sc1/newcontenttransitions.cpp

HEADERS  += \
            ../Common/common.h \
    lzg/lzg.h \
    lzg/internal.h \
    lzg/datacompressor.h \
    backendrestconnection.h \
    actions/action.h \
#    backendcommunicationhandler.h \
    tag.h \
    dbus_interfaces/displaydeviceinterface.h \
    dbus_interfaces/dash7serverinterface.h \
    dbus_interfaces/dash7endpointinterface.h \
    dbus_interfaces/dash7clientinterface.h \
    dbus_interfaces/basiccommunicationinterface.h \
    dbus_interfaces/interfaces.h \
    controller_conf.h \
    controllercore.h \
    actions/contentactions.h \
    controller_logic/sc1/sc1_core.h \
    controller_logic/sc1/contentlist.h \
    controller_logic/es/es_core.h \
    controller_logic/sc1/dash7communicationstatemachine.h \
    controller_logic/sc1/applicationstatemachine.h \
    controller_logic/sc1/outdateddevices.h \
    controller_logic/sc1/newcontenttransitions.h

LIBS  += -lqjson
