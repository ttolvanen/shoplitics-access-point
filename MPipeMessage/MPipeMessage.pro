#-------------------------------------------------
#
# This project contains all the classes  that
# implement all the different MPipe messages used
# when communicating between the D7Client(gateway)
# & D7Server (AP)
#
#-------------------------------------------------

TEMPLATE                = lib
CONFIG                  += static
QT                      -= gui

HEADERS                 = mpipemessage.h \
    filesystemmessages.h \
    queryapimessages.h \
    systemapimessages.h \
    responsemessages.h \
    agaidiapimessages.h \
    loggermessages.h

SOURCES                 = mpipemessage.cpp \
    filesystemmessages.cpp \
    queryapimessages.cpp \
    systemapimessages.cpp \
    responsemessages.cpp \
    agaidiapimessages.cpp \
    loggermessages.cpp


INCLUDEPATH  +=  ../Common/ \
                 . ../CRC

CONFIG(debug, debug|release) {
    TARGET = mpipemessagesd
} else {
    TARGET = mpipemessages
}
