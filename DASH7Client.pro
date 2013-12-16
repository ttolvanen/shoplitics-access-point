
TEMPLATE = subdirs
CONFIG   += ordered
SUBDIRS  = CRC \
           MPipeMessage \
 #          APMaster \
    Client \
    NMEAReader \
    TagConfigurator \
    Controller
unix {
SUBDIRS  += CC430Programmer \
            UI \
            ModemStatusReader
}

 
