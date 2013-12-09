#-------------------------------------------------
#
# Project created by QtCreator 2013-09-24T09:45:09
#
# ModemStatusReader is used to read the current
# Cellular link status from the modem via serial-
# port. This is used only by the UI class atm.
#
#-------------------------------------------------

QT       -= gui

TARGET = ModemStatusReader
TEMPLATE = lib
CONFIG += staticlib

SOURCES += modemstatusreader.cpp

HEADERS += modemstatusreader.h


