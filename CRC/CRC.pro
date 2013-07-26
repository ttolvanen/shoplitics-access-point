#-------------------------------------------------
#
# Project created by QtCreator 2011-10-24T10:30:03
#
#-------------------------------------------------

TEMPLATE  = lib
CONFIG   += static
QT       -= gui

CONFIG   -= app_bundle


SOURCES += \
    crc16.cpp \
    crc32.cpp

HEADERS += \
    crc16.h \
    crc32.h


CONFIG(debug, debug|release) {
    TARGET = crc16d
} else {
    TARGET = crc16
}
