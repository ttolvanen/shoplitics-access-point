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

win32 {
    INCLUDEPATH += ../../../qextserialport/src

    CONFIG(debug, debug|release) {
        LIBS += -L../Client/debug -lClient
        LIBS  += -L../../../qextserialport-build-desktop/src/build -lqextserialportd
    } else {
        LIBS += -L../Client/release -lClient
        LIBS  += -L../../../qextserialport-build-desktop/src/build -lqextserialport
    }
}
unix {
    LIBS += -L../Client -lClient
#    LIBS += -L/home/mnordstr/Code/DASH7/DASH7Client-build-desktop/Debug/Client -lClient
    CONFIG(debug, debug|release) {
        LIBS  += -lqextserialportd
    } else {
        LIBS  += -lqextserialport
    }
}

SOURCES += main.cpp\
        mainwindow.cpp

HEADERS  += mainwindow.h

FORMS    += mainwindow.ui




