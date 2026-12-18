#ifndef DOCUMENT_H
#define DOCUMENT_H

#include "Model/Buffer.h"
#include "Model/Observer.h"
#include "Model/Position.h"
#include "Model/UndoHistory.h"

#include <cstddef>
#include <limits>
#include <string>
#include <string_view>

namespace Nib {

class Document {
public:
    static constexpr size_t k_EndOfLine = std::numeric_limits<size_t>::max();

    Document(Subject &subject, std::string filename);

    const Buffer &GetBuffer() const;
    Position GetCursor() const;
    size_t GetWantCol() const;
    const std::string &GetFilename() const;

    void MoveCursor(Position to, size_t wantCol);
    void StartTyping();
    void StopTyping();

    Position InsertText(Position at, const std::string &text);
    void InsertAtCursor(const std::string &text);
    void InsertLines(size_t row, const std::string &text);
    std::string EraseText(Position from, Position to);
    std::string EraseLines(size_t first, size_t last);
    void JoinLines(size_t count);

    bool Undo(size_t n);
    void CloseUndoGroup();

    bool Save(const std::string &path);
    bool InsertFile(const std::string &path);

private:
    static constexpr std::string_view k_SentenceEnds = ".!?";

    Position ApplyInsert(Position at, std::string text);
    std::string ApplyErase(Position from, Position to);
    size_t GetMaxCol() const;
    void ClampCursor();

    static std::string FindJoinSpaces(const std::string &line, const std::string &next);

    Subject &m_Subject;
    Buffer m_Buffer;
    UndoHistory m_History;
    Position m_Cursor;
    size_t m_WantCol = 0;
    bool m_Typing = false;
    std::string m_Filename;
};

} // namespace Nib

#endif
