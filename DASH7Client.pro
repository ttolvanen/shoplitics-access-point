
TEMPLATE = subdirs
CONFIG   += ordered
SUBDIRS  = CRC \
           MPipeMessage \
 #          APMaster \
    Client \
    NMEAReader \
    TagConfigurator \
    Controller \
    UI
unix {
SUBDIRS  += CC430Programmer
}

 
