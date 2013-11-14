#ifndef RAWOUTPUTUITAB_H
#define RAWOUTPUTUITAB_H

#include <QList>
#include "uitab.h"
#include "ui.h"

#define MAX_BUFFER_LINES (MAX_ROWS * 3)

class RawOutputUiTab : public UiTab
{
Q_OBJECT
public:
    RawOutputUiTab();

private slots:
    void rawInput(const QString &input);
//    void rawInput(const QByteArray &input);
    void drawData();
    void flushTempBuffer();
public slots:
    void scrollUp(int lineCount);
    void scrollDown(int lineCount);
    void drawBackground();
    bool input(int key);

private:
    QQueue<QString> m_dataBuffer;
    QQueue<QString> m_tempBuffer;   ///< Used to store data when m_linePointer is not pointing at the end of the m_dataBuffer
    int m_linePointer;  ///< line pointer points to the lowest line seen on the screen
};

#endif // RAWOUTPUTUITAB_H
