
TEMPLATE                = lib
CONFIG                  += static
QT                      -= gui
#QT                      += dbus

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
                 . ../CRC16
#    INCLUDEPATH  += /home/mnordstr/Code/UBHV/BaseStation/AP/trunk/build/debug/Messages/
#    LIBS  += /home/mnordstr/Code/UBHV/BaseStation/AP/trunk/build/debug/Messages/libmessagesd.a

CONFIG(debug, debug|release) {
    TARGET = mpipemessagesd
} else {
    TARGET = mpipemessages
}
