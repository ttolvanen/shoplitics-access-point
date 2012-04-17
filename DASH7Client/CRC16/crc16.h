#ifndef CRC16_H
#define CRC16_H

#include <QtGlobal>

class CRC16
{
private:
    static unsigned short const crctable[256];

    CRC16() {};

public:
    static void CRC16_InitChecksum( unsigned short &crcvalue );
    static void CRC16_Update( quint16 &crcvalue, const quint8 data );
    static void CRC16_UpdateChecksum( unsigned short &crcvalue, const void *data, int length );
    static void CRC16_FinishChecksum( unsigned short &crcvalue );
    static unsigned short CRC16_BlockChecksum( const void *data, int length );
};

#endif // CRC16_H
