#-------------------------------------------------
#
# Project created by QtCreator 2013-09-16T16:00:22
#
#-------------------------------------------------

QT       += core
QT       -= gui

TARGET    = UI
CONFIG   += staticlib
CONFIG   += console
CONFIG   -= app_bundle

TEMPLATE = lib


SOURCES += \
    ui.cpp

LIBS += -lncurses

HEADERS += \
    ui.h
