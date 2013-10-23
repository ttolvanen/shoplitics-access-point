#include "requestcache.h"

RequestCache::RequestCache(int blockSize, QObject *parent) : QObject(parent)
{
    m_blockSize = blockSize;

    /// Load all cache files from disk
    QDir cacheDir("requestcache");
    if(!cacheDir.exists())
    {
        /// Create directory if it doesn't exist
        cacheDir.setPath(".");
        cacheDir.mkdir("requestcache");
        /// No need to try to parse request files if the directory didn't exist
        return;
    }
    /// Filter out all the non-request cache files (normally there should be none, but do it just in case anyway)
    /// @todo Add more checks (some sort of identifier/magic number at the beginning of the file?)
//    QStringList files = cacheDir.entryList().filter(QRegExp("^rc_\\d+$"));
    m_cacheFileList = cacheDir.entryList().filter(QRegExp("^rc_\\d+$"));

    for(int i = 0; i < m_cacheFileList.size(); i++)
    {
        m_cacheFileList[i] = "requestcache/" + m_cacheFileList.at(i);
    }
//    foreach(QString fileName, files)
//    {
//        QFile *file = new QFile("requestcache/" + fileName);
//        m_cacheFileList.append(file);
//    }
}

RequestCache::~RequestCache()
{
    /// Write temp list to file
    this->flush();
    //foreach(QFile *file, m_cacheFileList)
    //{
        //file->close();
    //}
    //qDeleteAll(m_cacheFileList);
}

bool RequestCache::cacheRequest(RestRequest *request)
{
    /// Check if the temp list is full, if it is write its contents to file first before appending the new request
    if(m_tempCacheList.size() >= m_blockSize)
    {
        if(!this->flush()) return false;
    }
    /// Check if this is a PostRtls request
    if(request->type() == BackendRestConnection::PostRtls)
    {
        /// Check if there is an Rtls Request in the temp cache list that we could add the data to
        foreach (RestRequest *req, m_tempCacheList)
        {
            if(req->type() == BackendRestConnection::PostRtls)
            {
                /// Check if there is room for more data in the request
                /// @todo check the data size instead of the list length
                if(req->rawData().toMap().value("RtlsMessages").toList().length() < 3)
                {
                    QVariantMap tempMap = req->rawData().toMap();
                    QVariantList tempList = tempMap.value("RtlsMessages").toList();
                    tempList.append(request->rawData().toMap().value("RtlsMessages").toList().first());
                    tempMap.insert("RtlsMessages", tempList);
                    req->setData(tempMap);
                    /// Delete unnecessary request object
                    /// @warning This is potentially dangerous!
                    delete request;
                    return true;
                }
            }
        }
    }
    m_tempCacheList.append(request);
#ifdef USE_UI
        emit rawOutput("Temp cache list size: " + QString::number(m_tempCacheList.size()));
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Temp cache list size: " << m_tempCacheList.size();
#endif
    return true;
}

bool RequestCache::readBlock(QList<RestRequest *> &requestQueue)
{
    /// Return true only if we actually add stuff to the given requestQueue
    bool retval = false;
    /// Check if there are any cache files, if not then use the m_tempCacheList
    if(m_cacheFileList.isEmpty())
    {
        while(!m_tempCacheList.isEmpty())
        {
            requestQueue.append(m_tempCacheList.takeFirst());
            retval = true;
        }
        return retval;
    }
    /// Open the first file in the list
    QFile file(m_cacheFileList.takeFirst());
//    QFile *file = m_cacheFileList.takeFirst();
    /// Open file for reading
    if(file.open(QIODevice::ReadOnly))
    {
        /// Don't do anything if the file is empty
        if(file.size() == 0) return false;
        QJson::Parser parser;
        bool ok = false;
        /// Read all data from the file
        /// @todo Use some other read method so we can check easier that if we read everything
        QByteArray data = file.readAll();
//        /// Decompress data
//        data = qUncompress(data);
        /// Check if the decompression was successful
        if(data.isEmpty())
        {
            /// File data was corrupted, delete file and try the next one
#ifdef USE_UI
            emit rawOutput("RequestCache error: Cache file " + file.fileName() + " was corrupted");
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "RequestCache error: Cache file " << file.fileName() << " was corrupted";
#endif
            file.remove();
//            delete file;
            return this->readBlock(requestQueue);
        }

        QVariantList requestCache = parser.parse(data, &ok).toList();

        /// Add parsed requests to the queue
        foreach(QVariant var, requestCache)
        {
            RestRequest *request = new RestRequest(var.toMap());
            QObject::connect(request, SIGNAL(rawOutput(QString)), this, SIGNAL(rawOutput(QString)));
            requestQueue.append(request);
            retval = true;
        }

        /// Delete file
        file.remove();
//        delete file;
#ifdef USE_UI
        emit rawOutput("Request cache file count: " + QString::number(m_cacheFileList.size()));
#else
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request cache file count: " << m_cacheFileList.size();
#endif
        return retval;
    }
    else
    {
        m_cacheFileList.prepend(file.fileName());
        return retval;
    }
}

bool RequestCache::isEmpty() const
{
    return (m_cacheFileList.isEmpty() && m_tempCacheList.isEmpty());
}

bool RequestCache::flush()
{
    /// Check if there is anything to write
    if(m_tempCacheList.isEmpty()) return true;  ///< Or false?
    /// Create new file
    /// @todo Change the msecs since epoch to a running id number?
    ///       This approach might result in some requests be sent in an incorrect order if the clock is wrong.
    ///       But then again is that so dangerous? We should be able to live with that.
    QFile file("requestcache/rc_" + QString::number(QDateTime::currentMSecsSinceEpoch()).rightJustified(15, '0'), this);
    if(file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        QByteArray data;
        QJson::Serializer serializer;
        QVariantList requests;
        RestRequest *request;

        /// Convert the requests in the cache list into QVariant(Map)s
        while(!m_tempCacheList.isEmpty())
        {
            request = m_tempCacheList.takeFirst();
            requests.append(request->toMap());
            delete request;
        }

        /// Serialize the data and write it to the end of the cache file
        if(!requests.isEmpty())
        {
            /// Serialize
#if defined(Q_WS_QWS)
            serializer.setIndentMode(QJson::IndentCompact);
#endif
            data = serializer.serialize(requests);
//            /// Compress
//            data = qCompress(data);
            /// Write data and close file
            file.write(data);
            file.close();
            /// insert filename into the file list
            m_cacheFileList.append(file.fileName());
#ifdef USE_UI
            emit rawOutput("Request cache file count: " + QString::number(m_cacheFileList.size()));
#else
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "Request cache file count: " << m_cacheFileList.size();
#endif
        }
        else
        {
            /// Check if there is anything to write, if not destroy file
            /// Should never happen!
            file.remove();
//            delete file;
        }
        return true;
    }
    else
    {
//        delete file;
        return false;
    }
}

