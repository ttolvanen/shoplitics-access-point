#-------------------------------------------------
#
# Project created by QtCreator 2012-11-15T13:50:30
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = TagConfigurator
TEMPLATE = app

INCLUDEPATH += ../Client \
               ../Common/ \
               ../MPipeMessage \
               ../CRC16

SOURCES += main.cpp\
        mainwindow.cpp

HEADERS  += mainwindow.h

FORMS    += mainwindow.ui

#LIBS += -L../Client -lClient
LIBS += -L/home/mnordstr/Code/DASH7/DASH7Client-build-desktop/Debug/Client -lClient

CONFIG(debug, debug|release) {
    LIBS  += -lqextserialportd
} else {
    LIBS  += -lqextserialport
}
