#-------------------------------------------------
#
# Project created by QtCreator 2011-10-27T16:41:28
#
#-------------------------------------------------

QT       += core gui dbus

TARGET = DASH7Browser
TEMPLATE = app


SOURCES += main.cpp\
        dash7browser.cpp\
#        /home/mnordstr/Code/DASH7/DASH7Client/AccessPoint/mpipe.cpp\
        ../MPipeMessage/mpipemessage.cpp\
        ../MPipeMessage/filesystemmessages.cpp\
        ../MPipeMessage/queryapimessages.cpp\
        ../MPipeMessage/responsemessages.cpp\
        ../MPipeMessage/systemapimessages.cpp\
        ../CRC16/crc16.cpp \
#        ../Controller/clientinterface.cpp \
    qwidgetlayout.cpp

HEADERS  += dash7browser.h \
            qwidgetlayout.h \
#            ../Controller/clientinterface.h
#            /home/mnordstr/Code/DASH7/DASH7Client/AccessPoint/mpipe.h

FORMS    += dash7browser.ui

INCLUDEPATH  += . ../AccessPoint\
                ../MPipeMessage\
                ../CRC16\
                ../Controller

CONFIG(debug, debug|release) {
    LIBS    += ../../../DASH7Client-build-desktop/Debug/AccessPoint/libAccessPoint.a
} else {
    LIBS    += ../../../DASH7Client-build-desktop/Release/AccessPoint/libAccessPoint.a
}

CONFIG(debug, debug|release){
    LIBS  += -lqextserialportd
} else {
    LIBS  += -lqextserialport
}
