#ifndef DOCUMENT_H
#define DOCUMENT_H

#include "Model/Buffer.h"
#include "Model/Observer.h"
#include "Model/Position.h"
#include "Model/UndoHistory.h"

#include <cstddef>
#include <filesystem>
#include <limits>
#include <string>
#include <string_view>

namespace Nib {

class Document {
public:
    static constexpr size_t k_EndOfLine = std::numeric_limits<size_t>::max();
    static constexpr size_t k_KeepWantCol = std::numeric_limits<size_t>::max() - 1;

    static bool IsFileReadable(const std::filesystem::path &path);

    Document(Subject &subject, size_t id, std::filesystem::path filename);

    size_t GetId() const
    {
        return m_Id;
    }

    const Buffer &GetBuffer() const
    {
        return m_Buffer;
    }

    Position GetCursor() const
    {
        return m_Cursor;
    }

    size_t GetWantCol() const
    {
        return m_WantCol;
    }

    const std::filesystem::path &GetFilename() const
    {
        return m_Filename;
    }

    bool IsSameFile(const std::filesystem::path &path) const;

    bool IsReadOnly() const
    {
        return m_ReadOnly;
    }

    void MoveCursor(Position to, size_t wantCol);

    void StartTyping()
    {
        m_Typing = true;
    }

    void StopTyping();

    Position InsertText(Position at, const std::string &text);
    void InsertAtColumn(size_t row, size_t column, const std::string &text, bool pad);
    void InsertBlock(size_t row, size_t column, const std::string &text);
    void SplitTabAt(size_t row, size_t column);
    void InsertAtCursor(const std::string &text);
    void InsertLines(size_t row, const std::string &text);
    std::string EraseText(Position from, Position to);
    std::string EraseLines(size_t first, size_t last);
    void JoinLines(size_t count);

    bool Undo(size_t n);
    bool Redo(size_t n);
    void CloseUndoGroup();

    bool Save(const std::filesystem::path &path);
    bool InsertFile(const std::filesystem::path &path);

private:
    static constexpr std::string_view k_SentenceEnds = ".!?";

    Position ApplyInsert(Position at, std::string text);
    std::string ApplyErase(Position from, Position to);
    size_t GetMaxCol() const;
    void ClampCursor();
    size_t ComputeWantCol(size_t col) const;

    static std::string_view FindJoinSpaces(std::string_view line, std::string_view next);
    static std::filesystem::path MakeCanonical(const std::filesystem::path &path);
    static bool IsFileReadOnly(const std::filesystem::path &path);

    Subject &m_Subject;
    size_t m_Id;
    Buffer m_Buffer;
    UndoHistory m_History;
    Position m_Cursor;
    size_t m_WantCol = 0;
    bool m_Typing = false;
    std::filesystem::path m_Filename;
    bool m_ReadOnly = false;
};

} // namespace Nib

#endif
