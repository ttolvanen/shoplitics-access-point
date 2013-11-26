#-------------------------------------------------
#
# Project created by QtCreator 2012-10-25T13:50:39
#
# This software is used to program the CC430 via
# the serial port
#
#-------------------------------------------------

QT       += core

QT       -= gui
QT       -= network

TARGET = CC430Programmer
CONFIG   += console
CONFIG   -= app_bundle

TEMPLATE = app

#CONFIG(debug, debug|release) {
#    LIBS  += -lqextserialportd
#} else {
#    LIBS  += -lqextserialport
#}

SOURCES += main.cpp \
    cc430programmer.cpp

HEADERS += \
    cc430programmer.h

LIBS  += -largtable2
