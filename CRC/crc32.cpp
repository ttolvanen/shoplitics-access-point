#include "crc32.h"

#define CRC32_INIT_VALUE	0xffffffff
#define CRC32_XOR_VALUE		0xffffffff

quint32 calculateCRC32(const QByteArray &data)
{
//    char buf[BUFSIZE];
     char *buf = data.data();
     quint32 crc32 = 0;
     int i = 0;

     crc32 = CRC32_INIT_VALUE;

     for(i = 0; i < data.length(); i++)
     {
         crc32 = (crc32 >> 8) ^ crc32_tab[(crc32 & 0xff) ^ (buf[i] & 0xff)];
     }

     crc32 ^= CRC32_XOR_VALUE;

     return crc32;
}
