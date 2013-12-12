#ifndef REQUESTCACHE_H
#define REQUESTCACHE_H

#include <QFile>
#include <QDir>
#include "backendrestconnection.h"

class RestRequest;

class RequestCache : public QObject
{
    Q_OBJECT
public:
    RequestCache(int blockSize, QObject *parent = 0);
    ~RequestCache();

    bool cacheRequest(RestRequest *request);
    bool readBlock(QList<RestRequest *> &requestQueue);

    bool isEmpty() const;

    /// This method writes the requestCache internal request buffer to file
    bool flush();

    int size() const
    {
        return m_cacheFileList.size();
    }
signals:
    void rawOutput(const QString &output) const;

private:
    RequestCache();

    int m_blockSize;                        ///< determines how many requests are stored in the temp cache list until it's written to a file
    QList<RestRequest*> m_tempCacheList;    ///< The requests are written to a file when this list is full
    QStringList m_cacheFileList;
};

#endif  //REQUESTCACHE_H
