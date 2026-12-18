#include "Model/Session.h"
#include "Model/Buffer.h"
#include "Model/Position.h"

#include <algorithm>
#include <utility>

namespace Nib {

InsertSession::InsertSession(Document &document):
    m_Document{document}
{
}

void InsertSession::Start(size_t count, bool opensLine)
{
    m_Typed.clear();
    m_Count = std::max<size_t>(count, 1);
    m_OpensLine = opensLine;
}

void InsertSession::Type(char c)
{
    m_Document.InsertAtCursor(std::string(1, c));
    m_Typed.push_back(c);
}

void InsertSession::EraseBackward()
{
    Position cur = m_Document.GetCursor();
    Position prev = cur;
    if (prev.col > 0) {
        --prev.col;
    } else if (prev.row > 0) {
        prev = m_Document.GetBuffer().GetLineEnd(prev.row - 1);
    } else {
        return;
    }

    m_Document.EraseText(prev, cur);
    if (!m_Typed.empty()) {
        m_Typed.pop_back();
    }
}

void InsertSession::Finish()
{
    std::string text = m_OpensLine ? "\n" + m_Typed : m_Typed;
    for (size_t i = 1; i < m_Count && !text.empty(); ++i) {
        m_Document.InsertAtCursor(text);
    }

    m_Typed.clear();
}

ReplaceSession::ReplaceSession(Document &document):
    m_Document{document}
{
}

void ReplaceSession::Start(size_t count)
{
    m_Replaced.clear();
    m_Count = std::max<size_t>(count, 1);
}

void ReplaceSession::Type(char c)
{
    Position cur = m_Document.GetCursor();
    std::string original;
    if (c != '\n' && cur.col < m_Document.GetBuffer().GetLine(cur.row).size()) {
        original = m_Document.EraseText(cur, {cur.row, cur.col + 1});
    }

    m_Document.InsertAtCursor(std::string(1, c));
    m_Replaced.push_back({c, std::move(original)});
}

void ReplaceSession::EraseBackward()
{
    Position cur = m_Document.GetCursor();
    if (m_Replaced.empty()) {
        if (cur.col > 0) {
            m_Document.MoveCursor({cur.row, cur.col - 1}, cur.col - 1);
        }

        return;
    }

    ReplacedChar last = std::move(m_Replaced.back());
    m_Replaced.pop_back();

    Position prev = cur.col > 0 ? Position{cur.row, cur.col - 1} : m_Document.GetBuffer().GetLineEnd(cur.row - 1);
    m_Document.EraseText(prev, cur);
    if (!last.original.empty()) {
        m_Document.InsertText(prev, last.original);
    }
}

void ReplaceSession::Finish()
{
    std::string typed;
    for (const ReplacedChar &r : m_Replaced) {
        typed += r.typed;
    }

    for (size_t i = 1; i < m_Count; ++i) {
        for (char c : typed) {
            Type(c);
        }
    }

    m_Replaced.clear();
}

} // namespace Nib
