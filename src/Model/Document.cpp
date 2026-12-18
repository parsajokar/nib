#include "Model/Document.h"
#include "Model/Change.h"
#include "Model/Utf8.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <memory>
#include <system_error>
#include <utility>
#include <vector>

namespace Nib {

Document::Document(Subject &subject, size_t id, std::filesystem::path filename):
    m_Subject{subject},
    m_Id{id},
    m_Filename{std::move(filename)}
{
    if (m_Filename.empty()) {
        return;
    }

    m_Buffer.Load(m_Filename);
    m_ReadOnly = IsFileReadOnly(m_Filename);

    m_Cursor.col = m_Buffer.GetFirstNonBlank(0);
    ClampCursor();
    m_WantCol = ComputeWantCol(m_Cursor.col);
}

size_t Document::GetId() const
{
    return m_Id;
}

const Buffer &Document::GetBuffer() const
{
    return m_Buffer;
}

Position Document::GetCursor() const
{
    return m_Cursor;
}

size_t Document::GetWantCol() const
{
    return m_WantCol;
}

const std::filesystem::path &Document::GetFilename() const
{
    return m_Filename;
}

bool Document::IsSameFile(const std::filesystem::path &path) const
{
    if (m_Filename.empty() || path.empty()) {
        return false;
    }

    return MakeCanonical(m_Filename) == MakeCanonical(path);
}

bool Document::IsReadOnly() const
{
    return m_ReadOnly;
}

Position Document::ApplyInsert(Position at, std::string text)
{
    auto change = std::make_unique<InsertTextChange>(at, std::move(text));
    change->Apply(m_Buffer);

    Position end = change->GetEnd();
    m_History.Record(std::move(change), m_Cursor);

    return end;
}

std::string Document::ApplyErase(Position from, Position to)
{
    auto change = std::make_unique<EraseTextChange>(from, to);
    change->Apply(m_Buffer);

    std::string erased = change->GetErased();
    m_History.Record(std::move(change), m_Cursor);

    return erased;
}

size_t Document::GetMaxCol() const
{
    if (m_Typing) {
        return m_Buffer.GetLine(m_Cursor.row).size();
    }

    return m_Buffer.GetLastCol(m_Cursor.row);
}

void Document::ClampCursor()
{
    m_Cursor.row = std::min(m_Cursor.row, m_Buffer.GetLineCount() - 1);
    m_Cursor.col = std::min(m_Cursor.col, GetMaxCol());
}

size_t Document::ComputeWantCol(size_t col) const
{
    if (col == k_EndOfLine) {
        return k_EndOfLine;
    }

    return Utf8::ComputeColumns(m_Buffer.GetLine(m_Cursor.row), col);
}

void Document::MoveCursor(Position to, size_t wantCol)
{
    m_Cursor = to;
    ClampCursor();
    if (wantCol != k_KeepWantCol) {
        m_WantCol = ComputeWantCol(wantCol);
    }

    m_Subject.NotifyObservers();
}

void Document::StartTyping()
{
    m_Typing = true;
}

void Document::StopTyping()
{
    if (!m_Typing) {
        return;
    }

    m_Typing = false;
    m_Cursor.col = Utf8::FindPrevChar(m_Buffer.GetLine(m_Cursor.row), m_Cursor.col);

    ClampCursor();
    m_WantCol = ComputeWantCol(m_Cursor.col);

    m_Subject.NotifyObservers();
}

Position Document::InsertText(Position at, const std::string &text)
{
    Position end = ApplyInsert(at, text);

    m_Subject.NotifyObservers();

    return end;
}

void Document::InsertAtColumn(size_t row, size_t column, const std::string &text, bool pad)
{
    SplitTabAt(row, column);

    const std::string &line = m_Buffer.GetLine(row);
    size_t width = Utf8::ComputeColumns(line, line.size());
    if (width < column) {
        if (pad) {
            InsertText({row, line.size()}, std::string(column - width, ' ') + text);
        }

        return;
    }

    if (!text.empty()) {
        InsertText({row, Utf8::FindByteAtColumn(line, column)}, text);
    }
}

void Document::InsertBlock(size_t row, size_t column, const std::string &text)
{
    std::vector<std::string> pieces;
    size_t width = 0;
    for (size_t start = 0; start <= text.size();) {
        size_t end = std::min(text.find('\n', start), text.size());
        pieces.push_back(text.substr(start, end - start));
        width = std::max(width, Utf8::ComputeColumns(pieces.back(), end - start));
        start = end + 1;
    }

    for (size_t i = 0; i < pieces.size(); ++i) {
        if (row + i == m_Buffer.GetLineCount()) {
            InsertText(m_Buffer.GetLineEnd(row + i - 1), "\n");
        }

        const std::string &line = m_Buffer.GetLine(row + i);
        std::string piece = pieces[i];
        if (Utf8::ComputeColumns(line, line.size()) > column) {
            piece += std::string(width - Utf8::ComputeColumns(piece, piece.size()), ' ');
        }

        InsertAtColumn(row + i, column, piece, true);
    }
}

void Document::SplitTabAt(size_t row, size_t column)
{
    std::string line = m_Buffer.GetLine(row);
    std::string split = Utf8::SplitTabAt(line, column);
    if (split == line) {
        return;
    }

    ApplyErase({row, 0}, {row, line.size()});
    ApplyInsert({row, 0}, split);
}

void Document::InsertAtCursor(const std::string &text)
{
    m_Cursor = ApplyInsert(m_Cursor, text);
    m_WantCol = ComputeWantCol(m_Cursor.col);

    m_Subject.NotifyObservers();
}

void Document::InsertLines(size_t row, const std::string &text)
{
    if (row < m_Buffer.GetLineCount()) {
        ApplyInsert({row, 0}, text);
    } else {
        ApplyInsert(m_Buffer.GetLineEnd(m_Buffer.GetLineCount() - 1), "\n" + text.substr(0, text.size() - 1));
    }

    m_Cursor = {row, 0};
    m_WantCol = 0;

    m_Subject.NotifyObservers();
}

std::string Document::EraseText(Position from, Position to)
{
    std::string erased = ApplyErase(from, to);

    m_Cursor = from;
    ClampCursor();
    m_WantCol = ComputeWantCol(m_Cursor.col);

    m_Subject.NotifyObservers();

    return erased;
}

std::string Document::EraseLines(size_t first, size_t last)
{
    Position end = m_Buffer.GetLineEnd(last);
    std::string text = m_Buffer.GetText({first, 0}, end) + "\n";

    if (last + 1 < m_Buffer.GetLineCount()) {
        ApplyErase({first, 0}, {last + 1, 0});
    } else if (first > 0) {
        ApplyErase(m_Buffer.GetLineEnd(first - 1), end);
    } else {
        ApplyErase({0, 0}, end);
    }

    m_Cursor = {std::min(first, m_Buffer.GetLineCount() - 1), 0};
    m_WantCol = 0;

    m_Subject.NotifyObservers();

    return text;
}

void Document::JoinLines(size_t count)
{
    size_t row = m_Cursor.row;
    size_t joinCol = 0;
    for (size_t i = 1; i < count; ++i) {
        size_t len = m_Buffer.GetLine(row).size();
        size_t lead = m_Buffer.GetFirstNonBlank(row + 1);
        std::string spaces = FindJoinSpaces(m_Buffer.GetLine(row), m_Buffer.GetLine(row + 1).substr(lead));
        ApplyErase({row, len}, {row + 1, lead});
        if (!spaces.empty()) {
            ApplyInsert({row, len}, spaces);
        }

        joinCol = len;
    }

    m_Cursor = {row, joinCol};
    ClampCursor();
    m_WantCol = ComputeWantCol(m_Cursor.col);

    m_Subject.NotifyObservers();
}

bool Document::Undo(size_t n)
{
    m_History.CloseGroup();

    size_t undone = 0;
    for (; undone < n && m_History.CanUndo(); ++undone) {
        m_Cursor = m_History.Undo(m_Buffer);
    }

    ClampCursor();
    m_WantCol = ComputeWantCol(m_Cursor.col);

    m_Subject.NotifyObservers();

    return undone == n;
}

bool Document::Redo(size_t n)
{
    m_History.CloseGroup();

    size_t redone = 0;
    for (; redone < n && m_History.CanRedo(); ++redone) {
        m_Cursor = m_History.Redo(m_Buffer);
    }

    ClampCursor();
    m_WantCol = ComputeWantCol(m_Cursor.col);

    m_Subject.NotifyObservers();

    return redone == n;
}

void Document::CloseUndoGroup()
{
    m_History.CloseGroup();
}

bool Document::Save(const std::filesystem::path &path)
{
    if (!IsFileReadable(path) || !m_Buffer.Save(path)) {
        if (IsSameFile(path)) {
            m_ReadOnly = IsFileReadOnly(path);
        }

        return false;
    }

    if (m_Filename.empty()) {
        m_Filename = path;
    }

    if (IsSameFile(path)) {
        m_Buffer.MarkSaved();
        m_ReadOnly = false;
    }

    return true;
}

bool Document::InsertFile(const std::filesystem::path &path)
{
    Buffer file;
    if (!file.Load(path)) {
        return false;
    }

    size_t last = file.GetLineCount() - 1;
    InsertLines(m_Cursor.row + 1, file.GetText({0, 0}, file.GetLineEnd(last)) + "\n");

    return true;
}

std::string Document::FindJoinSpaces(const std::string &line, const std::string &next)
{
    if (line.empty() || next.empty() || next.front() == ')') {
        return "";
    }

    if (std::isblank(static_cast<unsigned char>(line.back()))) {
        return "";
    }

    if (k_SentenceEnds.find(line.back()) != std::string_view::npos) {
        return "  ";
    }

    return " ";
}

std::filesystem::path Document::MakeCanonical(const std::filesystem::path &path)
{
    std::error_code error;
    std::filesystem::path canonical = std::filesystem::weakly_canonical(path, error);

    return error ? path : canonical;
}

bool Document::IsFileReadable(const std::filesystem::path &path)
{
    std::error_code error;
    if (!std::filesystem::exists(path, error)) {
        return true;
    }

    if (std::filesystem::is_directory(path, error)) {
        return false;
    }

    std::ifstream probe{path};

    return probe.is_open();
}

bool Document::IsFileReadOnly(const std::filesystem::path &path)
{
    std::error_code error;
    if (!std::filesystem::exists(path, error)) {
        return false;
    }

    std::ofstream probe{path, std::ios::app};

    return !probe.is_open();
}

} // namespace Nib
