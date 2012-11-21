
TEMPLATE = subdirs
CONFIG   += ordered
SUBDIRS  = CRC16 \
           MPipeMessage \
 #          APMaster \
    Client \
    NMEAReader \
    TagConfigurator
unix {
SUBDIRS  += CC430Programmer \
            Controller
}

 
