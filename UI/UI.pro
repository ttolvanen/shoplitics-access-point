#-------------------------------------------------
#
# Project created by QtCreator 2013-09-16T16:00:22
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
INCLUDEPATH += /home/agaidi/Code/qjson-master/src
} else {
#Use unix:embedded:INCLUDEPATH here instead of the above check?
unix:INCLUDEPATH  += /usr/include/qjson/
win32:INCLUDEPATH += ../../qjson-0.7.1/src/
}
