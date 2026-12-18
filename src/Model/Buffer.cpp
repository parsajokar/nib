#include "Model/Buffer.h"
#include "Model/Utf8.h"

#include <algorithm>
#include <fstream>
#include <utility>

namespace Nib {

Buffer::Buffer():
    m_Lines(1)
{
}

size_t Buffer::GetLineCount() const
{
    return m_Lines.size();
}

const std::string &Buffer::GetLine(size_t row) const
{
    return m_Lines.at(row);
}

Position Buffer::GetLineEnd(size_t row) const
{
    return {row, m_Lines.at(row).size()};
}

size_t Buffer::GetLastCol(size_t row) const
{
    const std::string &line = m_Lines.at(row);

    return Utf8::FindPrevChar(line, line.size());
}

size_t Buffer::GetFirstNonBlank(size_t row) const
{
    const std::string &line = m_Lines.at(row);

    return std::min(line.find_first_not_of(" \t"), line.size());
}

std::string Buffer::GetIndent(size_t row) const
{
    return m_Lines.at(row).substr(0, GetFirstNonBlank(row));
}

std::string Buffer::GetText(Position from, Position to) const
{
    std::string text;
    for (size_t r = from.row; r <= to.row; ++r) {
        const std::string &line = m_Lines.at(r);
        size_t start = r == from.row ? from.col : 0;
        size_t stop = r == to.row ? to.col : line.size();
        text += line.substr(start, stop - start);
        if (r < to.row) {
            text += '\n';
        }
    }

    return text;
}

bool Buffer::IsModified() const
{
    return m_Modified;
}

void Buffer::MarkSaved()
{
    m_Modified = false;
}

bool Buffer::Load(const std::filesystem::path &path)
{
    m_Lines.clear();
    m_Modified = false;

    std::ifstream in{path};
    for (std::string s; std::getline(in, s);) {
        m_Lines.push_back(std::move(s));
    }

    if (m_Lines.empty()) {
        m_Lines.emplace_back();
    }

    return static_cast<bool>(in.eof());
}

bool Buffer::Save(const std::filesystem::path &path)
{
    std::ofstream out{path};
    for (const std::string &s : m_Lines) {
        out << s << '\n';
    }

    out.flush();

    return static_cast<bool>(out);
}

Position Buffer::InsertText(Position at, const std::string &text)
{
    std::vector<std::string> pieces(1);
    for (char c : text) {
        if (c == '\n') {
            pieces.emplace_back();
        } else {
            pieces.back() += c;
        }
    }

    std::string &line = m_Lines.at(at.row);
    std::string head = line.substr(0, at.col);
    std::string tail = line.substr(at.col);

    Position end{at.row + pieces.size() - 1, pieces.back().size()};
    if (pieces.size() == 1) {
        end.col += head.size();
    }

    pieces.front().insert(0, head);
    pieces.back() += tail;

    line = pieces.front();
    m_Lines.insert(m_Lines.begin() + at.row + 1, pieces.begin() + 1, pieces.end());

    if (!text.empty()) {
        m_Modified = true;
    }

    return end;
}

std::string Buffer::EraseText(Position from, Position to)
{
    std::string erased = GetText(from, to);

    std::string head = m_Lines.at(from.row).substr(0, from.col);
    std::string tail = m_Lines.at(to.row).substr(to.col);

    m_Lines[from.row] = head + tail;
    m_Lines.erase(m_Lines.begin() + from.row + 1, m_Lines.begin() + to.row + 1);

    if (!erased.empty()) {
        m_Modified = true;
    }

    return erased;
}

} // namespace Nib
