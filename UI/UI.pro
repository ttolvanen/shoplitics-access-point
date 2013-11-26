#-------------------------------------------------
#
# Project created by QtCreator 2013-09-16T16:00:22
#
# This is a simple UI for the Controller software
# It should be mainly used when debugging
# It uses the ncurses library
#
#-------------------------------------------------

QT       += core \
            network

QT       -= gui

TARGET    = UI
CONFIG   += staticlib
CONFIG   += console
CONFIG   -= app_bundle

TEMPLATE = lib


SOURCES += \
    ui.cpp \
    userinput.cpp \
    backenduitab.cpp \ 
    testuitab.cpp \
    rtlsuitab.cpp \
    rawoutputuitab.cpp

#LIBS += -lncursesw \
#        -ltinfo \
#        -lqjson

HEADERS += \
    ui.h \
    userinput.h \
    backenduitab.h \
    uitab.h \
    testuitab.h \
    rtlsuitab.h \
    rawoutputuitab.h

INCLUDEPATH += ../Controller \
               ../Common/


linux-arm-angstrom-gnueabi-g++ {
    unix:INCLUDEPATH += /home/agaidi/Code/qjson-master/src
} else {
    unix:INCLUDEPATH  += /usr/include/qjson/
    win32:INCLUDEPATH += ../../qjson-0.7.1/src/
}

