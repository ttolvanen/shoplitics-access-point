
TEMPLATE = subdirs
CONFIG   += ordered
SUBDIRS  = CRC \
           MPipeMessage \
 #          APMaster \
    Client \
    NMEAReader \
    TagConfigurator
unix {
SUBDIRS  += CC430Programmer \
            Controller
}

 
