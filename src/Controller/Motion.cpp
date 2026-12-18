#include "Controller/Motion.h"
#include "Model/Document.h"
#include "Model/Utf8.h"

#include <algorithm>
#include <cctype>
#include <utility>

namespace Nib {

Motion::Motion(MotionKind kind):
    m_Kind{kind}
{
}

MotionKind Motion::GetKind() const
{
    return m_Kind;
}

Position Motion::FindTarget(const Editor &editor, size_t count) const
{
    return DoFindTarget(editor, std::max<size_t>(count, 1));
}

Position Motion::FindOperatorTarget(const Editor &editor, size_t count) const
{
    return DoFindOperatorTarget(editor, std::max<size_t>(count, 1));
}

bool Motion::HasTarget(const Editor &editor, size_t count) const
{
    return DoHasTarget(editor, std::max<size_t>(count, 1));
}

size_t Motion::FindWantCol(const Editor &editor, Position target) const
{
    return DoFindWantCol(editor, target);
}

void Motion::MoveCursor(Editor &editor, size_t count) const
{
    if (!HasTarget(editor, count)) {
        return;
    }

    Position target = FindTarget(editor, count);
    editor.GetDocument().MoveCursor(target, FindWantCol(editor, target));
}

Motion::Step Motion::StepForward(const Buffer &buffer, Position &p)
{
    const std::string &line = buffer.GetLine(p.row);
    if (p.col < line.size()) {
        p.col = Utf8::FindNextChar(line, p.col);
        return p.col < line.size() ? Step::k_InLine : Step::k_LineEnd;
    }

    if (p.row + 1 < buffer.GetLineCount()) {
        p = {p.row + 1, 0};
        return Step::k_NextLine;
    }

    return Step::k_Blocked;
}

bool Motion::StepBackward(const Buffer &buffer, Position &p)
{
    if (p.col > 0) {
        p.col = Utf8::FindPrevChar(buffer.GetLine(p.row), p.col);
        return true;
    }

    if (p.row > 0) {
        p = buffer.GetLineEnd(p.row - 1);
        return true;
    }

    return false;
}

size_t Motion::FindRowBelow(const Editor &editor, size_t n)
{
    const Document &document = editor.GetDocument();
    return std::min(document.GetCursor().row + n, document.GetBuffer().GetLineCount() - 1);
}

bool Motion::CanMoveDown(const Editor &editor, size_t n)
{
    const Document &document = editor.GetDocument();
    return n == 0 || document.GetCursor().row + 1 < document.GetBuffer().GetLineCount();
}

size_t Motion::FindFirstNonBlank(const Buffer &buffer, size_t row)
{
    return std::min(buffer.GetFirstNonBlank(row), buffer.GetLastCol(row));
}

Position Motion::DoFindOperatorTarget(const Editor &editor, size_t count) const
{
    return DoFindTarget(editor, count);
}

bool Motion::DoHasTarget(const Editor &, size_t) const
{
    return true;
}

size_t Motion::DoFindWantCol(const Editor &editor, Position target) const
{
    return std::min(target.col, editor.GetDocument().GetBuffer().GetLastCol(target.row));
}

LeftMotion::LeftMotion():
    Motion{MotionKind::k_Exclusive}
{
}

Position LeftMotion::DoFindTarget(const Editor &editor, size_t count) const
{
    const Document &document = editor.GetDocument();
    Position cur = document.GetCursor();
    const std::string &line = document.GetBuffer().GetLine(cur.row);
    for (size_t i = 0; i < count && cur.col > 0; ++i) {
        cur.col = Utf8::FindPrevChar(line, cur.col);
    }

    return cur;
}

RightMotion::RightMotion():
    Motion{MotionKind::k_Exclusive}
{
}

Position RightMotion::DoFindTarget(const Editor &editor, size_t count) const
{
    const Document &document = editor.GetDocument();
    Position cur = document.GetCursor();
    const std::string &line = document.GetBuffer().GetLine(cur.row);
    for (size_t i = 0; i < count && cur.col < line.size(); ++i) {
        cur.col = Utf8::FindNextChar(line, cur.col);
    }

    return cur;
}

VerticalMotion::VerticalMotion():
    Motion{MotionKind::k_Linewise}
{
}

Position VerticalMotion::FindTargetInRow(const Editor &editor, size_t row)
{
    const Buffer &buffer = editor.GetDocument().GetBuffer();
    size_t col = Utf8::FindColAtColumn(buffer.GetLine(row), editor.GetDocument().GetWantCol());

    return {row, std::min(col, buffer.GetLastCol(row))};
}

size_t VerticalMotion::DoFindWantCol(const Editor &, Position) const
{
    return Document::k_KeepWantCol;
}

Position DownMotion::DoFindTarget(const Editor &editor, size_t count) const
{
    return FindTargetInRow(editor, FindRowBelow(editor, count));
}

bool DownMotion::DoHasTarget(const Editor &editor, size_t count) const
{
    return CanMoveDown(editor, count);
}

Position UpMotion::DoFindTarget(const Editor &editor, size_t count) const
{
    size_t row = editor.GetDocument().GetCursor().row;

    return FindTargetInRow(editor, row - std::min(count, row));
}

bool UpMotion::DoHasTarget(const Editor &editor, size_t) const
{
    return editor.GetDocument().GetCursor().row > 0;
}

LineStartMotion::LineStartMotion():
    Motion{MotionKind::k_Exclusive}
{
}

Position LineStartMotion::DoFindTarget(const Editor &editor, size_t) const
{
    Position cur = editor.GetDocument().GetCursor();
    cur.col = 0;

    return cur;
}

FirstNonBlankMotion::FirstNonBlankMotion():
    Motion{MotionKind::k_Exclusive}
{
}

Position FirstNonBlankMotion::DoFindTarget(const Editor &editor, size_t) const
{
    const Document &document = editor.GetDocument();
    Position cur = document.GetCursor();
    cur.col = FindFirstNonBlank(document.GetBuffer(), cur.row);

    return cur;
}

WordMotion::WordMotion(MotionKind kind, bool big):
    Motion{kind},
    m_Big{big}
{
}

WordMotion::CharClass WordMotion::GetCharClass(const Buffer &buffer, Position p) const
{
    const std::string &line = buffer.GetLine(p.row);
    if (p.col >= line.size()) {
        return CharClass::k_Blank;
    }

    unsigned char c = static_cast<unsigned char>(line[p.col]);
    if (std::isblank(c)) {
        return CharClass::k_Blank;
    }

    if (m_Big || std::isalnum(c) || c == '_' || c >= 0x80) {
        return CharClass::k_Keyword;
    }

    return CharClass::k_Punctuation;
}

Position WordMotion::FindWordStart(const Editor &editor, size_t count, bool stopAtLineEnd) const
{
    const Document &document = editor.GetDocument();
    const Buffer &buffer = document.GetBuffer();
    Position p = document.GetCursor();
    for (size_t i = 0; i < count; ++i) {
        bool stop = stopAtLineEnd && i + 1 == count;
        CharClass start = GetCharClass(buffer, p);
        do {
            if (ShouldStop(StepForward(buffer, p), stop)) {
                return p;
            }
        } while (start != CharClass::k_Blank && GetCharClass(buffer, p) == start);

        while (GetCharClass(buffer, p) == CharClass::k_Blank && !buffer.GetLine(p.row).empty()) {
            if (ShouldStop(StepForward(buffer, p), stop)) {
                return p;
            }
        }
    }

    return p;
}

Position WordMotion::FindWordEnd(const Editor &editor, size_t count, bool stopAtWordEnd) const
{
    const Document &document = editor.GetDocument();
    const Buffer &buffer = document.GetBuffer();
    Position p = document.GetCursor();
    for (size_t i = 0; i < count; ++i) {
        CharClass start = GetCharClass(buffer, p);
        if (StepForward(buffer, p) == Step::k_Blocked) {
            return p;
        }

        bool wasAtWordEnd = start != CharClass::k_Blank && GetCharClass(buffer, p) != start;
        if (!(stopAtWordEnd && i == 0 && wasAtWordEnd)) {
            while (GetCharClass(buffer, p) == CharClass::k_Blank) {
                if (StepForward(buffer, p) == Step::k_Blocked) {
                    return p;
                }
            }

            CharClass word = GetCharClass(buffer, p);
            while (GetCharClass(buffer, p) == word) {
                StepForward(buffer, p);
            }
        }

        StepBackward(buffer, p);
    }

    return p;
}

bool WordMotion::ShouldStop(Step step, bool stopAtLineEnd)
{
    return step == Step::k_Blocked || (stopAtLineEnd && step != Step::k_InLine);
}

WordForwardMotion::WordForwardMotion(bool big):
    WordMotion{MotionKind::k_Exclusive, big}
{
}

Position WordForwardMotion::DoFindTarget(const Editor &editor, size_t count) const
{
    return FindWordStart(editor, count, false);
}

Position WordForwardMotion::DoFindOperatorTarget(const Editor &editor, size_t count) const
{
    return FindWordStart(editor, count, true);
}

WordBackwardMotion::WordBackwardMotion(bool big):
    WordMotion{MotionKind::k_Exclusive, big}
{
}

Position WordBackwardMotion::DoFindTarget(const Editor &editor, size_t count) const
{
    const Document &document = editor.GetDocument();
    const Buffer &buffer = document.GetBuffer();
    Position p = document.GetCursor();
    for (size_t i = 0; i < count; ++i) {
        if (!StepBackward(buffer, p)) {
            return p;
        }

        while (GetCharClass(buffer, p) == CharClass::k_Blank && !buffer.GetLine(p.row).empty()) {
            if (!StepBackward(buffer, p)) {
                return p;
            }
        }

        if (!buffer.GetLine(p.row).empty()) {
            CharClass word = GetCharClass(buffer, p);
            while (GetCharClass(buffer, p) == word) {
                if (!StepBackward(buffer, p)) {
                    return p;
                }
            }

            StepForward(buffer, p);
        }
    }

    return p;
}

WordEndMotion::WordEndMotion(bool big):
    WordMotion{MotionKind::k_Inclusive, big}
{
}

Position WordEndMotion::DoFindTarget(const Editor &editor, size_t count) const
{
    return FindWordEnd(editor, count, false);
}

ChangeWordMotion::ChangeWordMotion(bool big):
    WordMotion{MotionKind::k_Exclusive, big}
{
}

Position ChangeWordMotion::DoFindTarget(const Editor &editor, size_t count) const
{
    const Document &document = editor.GetDocument();
    const Buffer &buffer = document.GetBuffer();
    if (GetCharClass(buffer, document.GetCursor()) == CharClass::k_Blank) {
        return FindWordStart(editor, count, true);
    }

    Position end = FindWordEnd(editor, count, true);
    end.col = Utf8::FindNextChar(buffer.GetLine(end.row), end.col);

    return end;
}

FindCharMotion::FindCharMotion(MotionKind kind, std::string c, bool till, bool repeat):
    Motion{kind},
    m_Char{std::move(c)},
    m_Till{till},
    m_Repeat{repeat}
{
}

Position FindCharMotion::DoFindTarget(const Editor &editor, size_t count) const
{
    Position cur = editor.GetDocument().GetCursor();
    size_t col = FindCol(editor, count);
    if (col != std::string::npos) {
        cur.col = col;
    }

    return cur;
}

bool FindCharMotion::DoHasTarget(const Editor &editor, size_t count) const
{
    return FindCol(editor, count) != std::string::npos;
}

size_t FindCharMotion::FindCol(const Editor &editor, size_t count) const
{
    const Document &document = editor.GetDocument();
    Position cur = document.GetCursor();
    const std::string &line = document.GetBuffer().GetLine(cur.row);
    size_t col = cur.col;
    if (m_Till && m_Repeat) {
        size_t next = DoFindNext(line, col, m_Char);
        if (next != std::string::npos && DoStepBack(line, next) == col) {
            col = next;
        }
    }

    for (size_t i = 0; i < count && col != std::string::npos; ++i) {
        col = DoFindNext(line, col, m_Char);
    }

    if (m_Till && col != std::string::npos) {
        col = DoStepBack(line, col);
    }

    return col;
}

FindCharForwardMotion::FindCharForwardMotion(std::string c, bool till, bool repeat):
    FindCharMotion{MotionKind::k_Inclusive, std::move(c), till, repeat}
{
}

size_t FindCharForwardMotion::DoFindNext(const std::string &line, size_t col, const std::string &c) const
{
    return line.find(c, Utf8::FindNextChar(line, col));
}

size_t FindCharForwardMotion::DoStepBack(const std::string &line, size_t col) const
{
    return Utf8::FindPrevChar(line, col);
}

FindCharBackwardMotion::FindCharBackwardMotion(std::string c, bool till, bool repeat):
    FindCharMotion{MotionKind::k_Exclusive, std::move(c), till, repeat}
{
}

size_t FindCharBackwardMotion::DoFindNext(const std::string &line, size_t col, const std::string &c) const
{
    return col == 0 ? std::string::npos : line.rfind(c, col - 1);
}

size_t FindCharBackwardMotion::DoStepBack(const std::string &line, size_t col) const
{
    return Utf8::FindNextChar(line, col);
}

MatchBracketMotion::MatchBracketMotion():
    Motion{MotionKind::k_Inclusive}
{
}

Position MatchBracketMotion::DoFindTarget(const Editor &editor, size_t) const
{
    return FindMatch(editor);
}

bool MatchBracketMotion::DoHasTarget(const Editor &editor, size_t) const
{
    return FindMatch(editor) != editor.GetDocument().GetCursor();
}

Position MatchBracketMotion::FindMatch(const Editor &editor)
{
    const Document &document = editor.GetDocument();
    const Buffer &buffer = document.GetBuffer();
    Position cur = document.GetCursor();
    const std::string &line = buffer.GetLine(cur.row);
    size_t col = line.find_first_of(k_Brackets, cur.col);
    if (col == std::string::npos) {
        return cur;
    }

    char bracket = line[col];
    size_t half = k_Brackets.size() / 2;
    size_t index = k_Brackets.find(bracket);
    bool forward = index < half;
    char partner = k_Brackets[(index + half) % k_Brackets.size()];

    size_t depth = 0;
    Position p{cur.row, col};
    do {
        const std::string &text = buffer.GetLine(p.row);
        char c = p.col < text.size() ? text[p.col] : '\n';
        if (c == bracket) {
            ++depth;
        } else if (c == partner) {
            --depth;
        }

        if (depth == 0) {
            return p;
        }
    } while (forward ? StepForward(buffer, p) != Step::k_Blocked : StepBackward(buffer, p));

    return cur;
}

CurrentLineMotion::CurrentLineMotion():
    Motion{MotionKind::k_Linewise}
{
}

Position CurrentLineMotion::DoFindTarget(const Editor &editor, size_t count) const
{
    Position cur = editor.GetDocument().GetCursor();
    cur.row = FindRowBelow(editor, count - 1);

    return cur;
}

bool CurrentLineMotion::DoHasTarget(const Editor &editor, size_t count) const
{
    return CanMoveDown(editor, count - 1);
}

GoToLineMotion::GoToLineMotion(bool toLastLine):
    Motion{MotionKind::k_Linewise},
    m_ToLastLine{toLastLine}
{
}

Position GoToLineMotion::DoFindTarget(const Editor &editor, size_t count) const
{
    const Buffer &buffer = editor.GetDocument().GetBuffer();
    size_t line = m_ToLastLine ? buffer.GetLineCount() : count;
    Position target;
    target.row = std::min(line, buffer.GetLineCount()) - 1;
    target.col = FindFirstNonBlank(buffer, target.row);

    return target;
}

LineEndMotion::LineEndMotion():
    Motion{MotionKind::k_Inclusive}
{
}

Position LineEndMotion::DoFindTarget(const Editor &editor, size_t count) const
{
    size_t row = FindRowBelow(editor, count - 1);

    return {row, editor.GetDocument().GetBuffer().GetLastCol(row)};
}

bool LineEndMotion::DoHasTarget(const Editor &editor, size_t count) const
{
    return CanMoveDown(editor, count - 1);
}

size_t LineEndMotion::DoFindWantCol(const Editor &, Position) const
{
    return Document::k_EndOfLine;
}

SearchMotion::SearchMotion(SearchDirection direction):
    Motion{MotionKind::k_Exclusive},
    m_Direction{direction}
{
}

bool SearchMotion::IsForward(const Editor &editor) const
{
    return editor.GetLastSearch().IsForward() == (m_Direction == SearchDirection::k_Same);
}

Position SearchMotion::DoFindTarget(const Editor &editor, size_t count) const
{
    Position p;
    if (!FindMatch(editor, count, p)) {
        return editor.GetDocument().GetCursor();
    }

    return p;
}

bool SearchMotion::DoHasTarget(const Editor &editor, size_t count) const
{
    Position p;
    return FindMatch(editor, count, p);
}

bool SearchMotion::FindMatch(const Editor &editor, size_t count, Position &p) const
{
    const Document &document = editor.GetDocument();
    const std::string &pattern = editor.GetLastSearch().GetPattern();
    if (pattern.empty()) {
        return false;
    }

    const Buffer &buffer = document.GetBuffer();
    bool forward = IsForward(editor);
    p = document.GetCursor();
    for (size_t i = 0; i < count; ++i) {
        bool found = forward ? FindForward(buffer, pattern, p) : FindBackward(buffer, pattern, p);
        if (!found) {
            return false;
        }
    }

    return true;
}

bool SearchMotion::FindForward(const Buffer &buffer, const std::string &pattern, Position &p)
{
    size_t col = buffer.GetLine(p.row).find(pattern, p.col + 1);
    if (col != std::string::npos) {
        p.col = col;
        return true;
    }

    size_t lines = buffer.GetLineCount();
    for (size_t i = 1; i <= lines; ++i) {
        size_t row = (p.row + i) % lines;
        col = buffer.GetLine(row).find(pattern);
        if (col != std::string::npos) {
            p = {row, col};
            return true;
        }
    }

    return false;
}

bool SearchMotion::FindBackward(const Buffer &buffer, const std::string &pattern, Position &p)
{
    size_t col = p.col == 0 ? std::string::npos : buffer.GetLine(p.row).rfind(pattern, p.col - 1);
    if (col != std::string::npos) {
        p.col = col;
        return true;
    }

    size_t lines = buffer.GetLineCount();
    for (size_t i = 1; i <= lines; ++i) {
        size_t row = (p.row + lines - i) % lines;
        col = buffer.GetLine(row).rfind(pattern);
        if (col != std::string::npos) {
            p = {row, col};
            return true;
        }
    }

    return false;
}

} // namespace Nib
