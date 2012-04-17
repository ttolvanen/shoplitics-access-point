
QT       -= gui

#TARGET = AccessPoint
CONFIG   += static#console

TEMPLATE = lib#app

SOURCES += mpipe.cpp


CONFIG(debug, debug|release) {
    LIBS  += -lqextserialportd
} else {
    LIBS  += -lqextserialport
}

HEADERS += mpipe.h
