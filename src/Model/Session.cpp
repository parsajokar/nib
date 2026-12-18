#include "Model/Session.h"
#include "Model/Buffer.h"
#include "Model/Position.h"
#include "Model/Utf8.h"

#include <algorithm>
#include <utility>

namespace Nib {

void InsertSession::Start(Document &document, size_t count, bool opensLine)
{
    m_Document = &document;
    m_Typed.clear();
    m_Count = std::max<size_t>(count, 1);
    m_OpensLine = opensLine;
    m_AutoIndent = 0;
    m_Block.reset();
}

void InsertSession::TargetBlock(const Region &region, bool append)
{
    size_t row = region.from.row;
    size_t column = append ? region.right : region.left;
    bool toLineEnd = append && region.toLineEnd;
    if (!toLineEnd) {
        for (size_t r = row; r <= region.to.row; ++r) {
            m_Document->SplitTabAt(r, column);
        }

        if (append) {
            m_Document->InsertAtColumn(row, column, "", true);
        }
    }

    const std::string &line = m_Document->GetBuffer().GetLine(row);
    size_t col = toLineEnd ? line.size() : Utf8::FindByteAtColumn(line, column);
    m_Document->MoveCursor({row, col}, col);
    m_Block = BlockTarget{{row, col}, region.to.row, column, toLineEnd, append};
}

void InsertSession::Type(const std::string &text)
{
    m_AutoIndent = 0;
    m_Document->InsertAtCursor(text);
    m_Typed += text;
}

void InsertSession::BreakLine()
{
    Position cur = m_Document->GetCursor();
    std::string indent = m_Document->GetBuffer().GetIndent(cur.row).substr(0, cur.col);
    RemoveUnusedIndent();

    Type("\n");
    Indent(indent);
}

void InsertSession::Indent(const std::string &indent)
{
    m_Document->InsertAtCursor(indent);
    m_Typed += indent;
    m_AutoIndent = indent.size();
}

void InsertSession::EraseBackward()
{
    m_AutoIndent = 0;

    Position cur = m_Document->GetCursor();
    Position prev = cur;
    if (prev.col > 0) {
        prev.col = Utf8::FindPrevChar(m_Document->GetBuffer().GetLine(prev.row), prev.col);
    } else if (prev.row > 0) {
        prev = m_Document->GetBuffer().GetLineEnd(prev.row - 1);
    } else {
        return;
    }

    m_Document->EraseText(prev, cur);
    if (!m_Typed.empty()) {
        m_Typed.erase(Utf8::FindPrevChar(m_Typed, m_Typed.size()));
    }
}

void InsertSession::Finish()
{
    RemoveUnusedIndent();

    std::string text = m_OpensLine ? "\n" + m_Typed : m_Typed;
    for (size_t i = 1; i < m_Count && !text.empty(); ++i) {
        m_Document->InsertAtCursor(text);
    }

    if (m_Block && !m_Typed.empty() && m_Typed.find('\n') == std::string::npos) {
        CopyToBlock();
    }

    m_Block.reset();
    m_Typed.clear();
}

void InsertSession::RemoveUnusedIndent()
{
    size_t row = m_Document->GetCursor().row;
    if (m_AutoIndent == 0 || m_Document->GetBuffer().GetLine(row).size() != m_AutoIndent) {
        return;
    }

    m_Document->EraseText({row, 0}, {row, m_AutoIndent});
    m_Typed.erase(m_Typed.size() - m_AutoIndent);
    m_AutoIndent = 0;
}

void InsertSession::CopyToBlock()
{
    m_Document->StopTyping();
    for (size_t row = m_Block->start.row + 1; row <= m_Block->lastRow; ++row) {
        if (m_Block->toLineEnd) {
            m_Document->InsertText(m_Document->GetBuffer().GetLineEnd(row), m_Typed);
        } else {
            m_Document->InsertAtColumn(row, m_Block->column, m_Typed, m_Block->pad);
        }
    }

    m_Document->MoveCursor(m_Block->start, m_Block->start.col);
}

void ReplaceSession::Start(Document &document, size_t count)
{
    m_Document = &document;
    m_Replaced.clear();
    m_Count = std::max<size_t>(count, 1);
}

void ReplaceSession::Type(const std::string &text)
{
    Position cur = m_Document->GetCursor();
    const std::string &line = m_Document->GetBuffer().GetLine(cur.row);
    std::string original;
    if (text != "\n" && cur.col < line.size()) {
        original = m_Document->EraseText(cur, {cur.row, Utf8::FindNextChar(line, cur.col)});
    }

    m_Document->InsertAtCursor(text);
    m_Replaced.push_back({text, std::move(original)});
}

void ReplaceSession::EraseBackward()
{
    Position cur = m_Document->GetCursor();
    if (m_Replaced.empty()) {
        if (cur.col > 0) {
            size_t col = Utf8::FindPrevChar(m_Document->GetBuffer().GetLine(cur.row), cur.col);
            m_Document->MoveCursor({cur.row, col}, col);
        }

        return;
    }

    ReplacedChar last = std::move(m_Replaced.back());
    m_Replaced.pop_back();

    const Buffer &buffer = m_Document->GetBuffer();
    Position prev = cur.col > 0 ? Position{cur.row, Utf8::FindPrevChar(buffer.GetLine(cur.row), cur.col)} : buffer.GetLineEnd(cur.row - 1);
    m_Document->EraseText(prev, cur);
    if (!last.original.empty()) {
        m_Document->InsertText(prev, last.original);
    }
}

void ReplaceSession::Finish()
{
    std::vector<std::string> typed;
    for (const ReplacedChar &r : m_Replaced) {
        typed.push_back(r.typed);
    }

    for (size_t i = 1; i < m_Count; ++i) {
        for (const std::string &text : typed) {
            Type(text);
        }
    }

    m_Replaced.clear();
}

} // namespace Nib
