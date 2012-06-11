#ifndef DATACOMPRESSOR_H
#define DATACOMPRESSOR_H

#include <QByteArray>
#include <QDebug>
#include "internal.h"

namespace DataCompressor
{
    bool compressData(int compressionType, QByteArray &data);
    bool unCompressData(int compressionType, QByteArray &data);
}

#endif // DATACOMPRESSOR_H
