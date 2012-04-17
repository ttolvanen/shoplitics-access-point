#ifndef DATACOMPRESSOR_H
#define DATACOMPRESSOR_H

#include <QByteArray>
#include "internal.h"

namespace DataCompressor
{
    bool compressData(int compressionType, QByteArray &data);
}

#endif // DATACOMPRESSOR_H
