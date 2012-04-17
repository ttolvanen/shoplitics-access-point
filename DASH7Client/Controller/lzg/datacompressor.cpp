#include "datacompressor.h"

namespace DataCompressor
{
    bool compressData(int compressionType, QByteArray &data)
    {
        int resultLength = 0;
        quint8 *result;
        int maxEncSize;

        if(compressionType == 0x02) /// LZ77
        {
            maxEncSize = LZG_MaxEncodedSize(data.length());
            result= new quint8[maxEncSize];
            lzg_encoder_config_t config;
            config.level        = LZG_LEVEL_DEFAULT;
            config.fast         = LZG_TRUE;
            config.progressfun  = NULL;
            config.userdata     = NULL;

            resultLength = LZG_Encode((unsigned char*)data.data(), data.length(), result, maxEncSize, &config);
        }
        else
        {
            qDebug() << "Unsupported compression type!";
            return false;
        }
        if(resultLength > 0)
        {
#if QT_VERSION >= 0x040700
            data.setRawData((char*)result, resultLength);
#else
            data.clear();
            data.append((char*)result, resultLength);
#endif
            return true;
        }
        else
        {
            /// Can this ever happen?
            return false;
        }
    }
}
