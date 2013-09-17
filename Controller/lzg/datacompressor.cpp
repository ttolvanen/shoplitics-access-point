#include "datacompressor.h"

namespace DataCompressor
{
    bool compressData(int compressionType, QByteArray &data)
    {
//        quint8 *result;
//        int maxEncSize;

        if(compressionType == 0x02) /// LZ77
        {
            int encodeSize = 0;
            encodeSize = LZG_MaxEncodedSize(data.length());
            quint8 result[encodeSize];
            lzg_encoder_config_t config;
            config.level        = LZG_LEVEL_DEFAULT;
            config.fast         = LZG_TRUE;
            config.progressfun  = NULL;
            config.userdata     = NULL;

            encodeSize = LZG_Encode((unsigned char*)data.data(), data.length(), result, encodeSize, &config);

            if(encodeSize > 0)
            {
    //#if QT_VERSION >= 0x040700
    //            data.setRawData((char*)result, encodeSize);
    //#else
                data.clear();
                data.append((char*)result, encodeSize);
    //#endif
                return true;
            }
            else
            {
                /// Can this ever happen?
                return false;
            }
        }
        else
        {
//            qDebug() << "Unsupported compression type!";
            return false;
        }
    }

    bool unCompressData(int compressionType, QByteArray &data)
    {
        if(compressionType == 0x02) /// LZ77
        {
    //        quint8 result;
            quint32 decSize;
            /// Determine size of decompressed data
            decSize = LZG_DecodedSize((unsigned char*)data.data(), data.length());

            if (decSize)
            {
                quint8 result[decSize];
                decSize = LZG_Decode((unsigned char*)data.data(), data.length(), result, decSize);
                if(decSize)
                {
                    data.clear();
                    data.append((char*)result, decSize);
                    return true;
                }
                else
                {
                    return false;
                }
            }
            else
            {
                return false;
            }
        }
        else
        {
            return false;
        }
    }
}
