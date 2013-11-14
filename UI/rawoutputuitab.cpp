#include "rawoutputuitab.h"
#if defined(Q_WS_QWS)
#include <curses.h>
#else
#include <ncursesw/ncurses.h>
#endif

RawOutputUiTab::RawOutputUiTab() : UiTab("Raw Output")
{
    m_linePointer = 0;
    m_dataBuffer.reserve(MAX_BUFFER_LINES); ///< Reserve memory
}

/// @todo Figure out the best way to send this input data as a QByteArray to remove unnecessary conversions (is this possible?)
void RawOutputUiTab::rawInput(const QString &input)
{
    /// Divide the input text to separate lines
    int i = 0;
    /// If the m_linePointer is not pointing at the end of the m_dataBuffer, we must insert the data to the m_tempBuffer so the scrolling doesn't break
    if(m_linePointer == m_dataBuffer.size() - 1 || m_dataBuffer.isEmpty())
    {
        do
        {
            /// If the buffer is full, remove one line from it
            if(m_dataBuffer.size() >= MAX_BUFFER_LINES)
            {
                m_dataBuffer.dequeue();
            }
            else if(m_linePointer == m_dataBuffer.size() - 1)
            {
                /// Increment linepointer when the buffer isn't full and the pointer points to the end of the buffer
                m_linePointer++;
            }

            /// We prepend the current date&time to the beginning of the new line
            if(i == 0)
            {
                /// Insert a row while removing the newline & carriage return characters
                /// @todo In the future we should handle these characters properly
                m_dataBuffer.enqueue(QTime::currentTime().toString("HH:mm:ss.zzz") + " : " + input.left(MAX_COLS - 2 - 15).replace('\r', " ").replace('\n', " "));
                i += (MAX_COLS - 2 - 15);
            }
            else
            {
                m_dataBuffer.enqueue(input.mid(i, MAX_COLS - 2).replace('\r', " ").replace('\n', " "));
                i += (MAX_COLS - 2);
            }
        } while(i < input.length());
        drawBackground();
        drawData();
    }
    else
    {
        do
        {
            /// If the buffer is full, remove one line from it
            if(m_tempBuffer.size() >= MAX_BUFFER_LINES)
            {
                m_tempBuffer.dequeue();
            }

            /// We prepend the current date&time to the beginning of the new line
            if(i == 0)
            {
                /// Insert a row while removing the newline & carriage return characters
                /// @todo In the future we should handle these characters properly
                m_tempBuffer.enqueue(QTime::currentTime().toString("HH:mm:ss.zzz") + " : " + input.left(MAX_COLS - 2 - 15).replace('\r', " ").replace('\n', " "));
                i += (MAX_COLS - 2 - 15);
            }
            else
            {
                m_tempBuffer.enqueue(input.mid(i, MAX_COLS - 2).replace('\r', " ").replace('\n', " "));
                i += (MAX_COLS - 2);
            }
        } while(i < input.length());
    }
}

//void RawOutputUiTab::rawInput(const QByteArray &input)
//{
//    rawInput(QString(input));
//}

void RawOutputUiTab::flushTempBuffer()
{
    while(!m_tempBuffer.isEmpty())
    {
        /// If the buffer is full, remove one line from it
        if(m_dataBuffer.size() >= MAX_BUFFER_LINES)
        {
            m_dataBuffer.dequeue();
        }
        else
        {
            /// Increment linepointer when the buffer isn't full
            m_linePointer++;
        }
        m_dataBuffer.enqueue(m_tempBuffer.dequeue());
    }
}

void RawOutputUiTab::drawData()
{
    if(!m_selected) return;

    emit drawFrame();
}

void RawOutputUiTab::drawBackground()
{
    /// Don't do anything if this tab isn't selected
    if(!m_selected) return;
    /// Clear old data from screen
    clear();

//    if(!m_dataBuffer.isEmpty()) return;

    /// We print the data here as well so it will be printed as soon as the tab is changed
    /// @todo This logic (different draw-methods) should probably be changed)
    /// The only thing that is done in the drawData method is that it emits the drawFrame signal

    /// Print lines from (m_linePointer - MAX_ROWS + 2) or 0 to m_linePointer
    int i = m_linePointer - MAX_ROWS + 2;
    if(i < 0) i = 0;    /// Check if we went over (or under?) the buffer
    for(int j = 1; i < m_linePointer; i++, j++)
    {
        /// Move to next line
        move(j, 1);
        UI::addQStr(m_dataBuffer.at(i));
//        addstr(m_dataBuffer.at(i).data());
    }
}

void RawOutputUiTab::scrollUp(int lineCount)
{
    /// Don't scroll if the amount of data in the buffer is smaller than the screen size
    if(m_dataBuffer.size() < MAX_ROWS - 2) return;
    m_linePointer -= lineCount;
    /// When m_linePointer == MAX_ROWS - 2 then the top row of the screen contains the first line in the m_dataBuffer
    /// We obviously cannot scroll any higher because there's no more data
    if(m_linePointer < MAX_ROWS - 2)
    {
        m_linePointer = MAX_ROWS - 2;
    }
}

void RawOutputUiTab::scrollDown(int lineCount)
{
    /// Don't scroll if the amount of data in the buffer is smaller than the screen size
    if(m_dataBuffer.size() < MAX_ROWS - 2) return;
    /// Also don't do anything if we are already at the end
    if(m_linePointer == m_dataBuffer.size() - 1) return;
    m_linePointer += lineCount;
    if(m_linePointer >= m_dataBuffer.size() - 1)
    {
        m_linePointer = m_dataBuffer.size() - 1;
        /// m_linePointer points at the end now, flush the temp buffer
        flushTempBuffer();
    }
}

bool RawOutputUiTab::input(int key)
{
    switch(key)
    {
        case KEY_UP:
            scrollUp(1);
            drawBackground();
            drawData();
            return true;

        case KEY_DOWN:
            scrollDown(1);
            drawBackground();
            drawData();
            return true;

        case KEY_PPAGE:     ///< Page Up
            scrollUp(10);
            drawBackground();
            drawData();
            return true;

        case KEY_NPAGE:     ///< Page Down
            scrollDown(10);
            drawBackground();
            drawData();
            return true;

        default:
            return false;
    }
}
