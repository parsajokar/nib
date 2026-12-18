#ifndef MOTION_H
#define MOTION_H

#include "Model/Buffer.h"
#include "Model/Editor.h"
#include "Model/Position.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace Nib {

enum class MotionKind { k_Exclusive, k_Inclusive, k_Linewise };
enum class SearchDirection { k_Same, k_Opposite };

class Motion {
public:
    explicit Motion(MotionKind kind);

    MotionKind GetKind() const;
    Position FindTarget(const Editor &editor, size_t count) const;
    Position FindOperatorTarget(const Editor &editor, size_t count) const;
    bool HasTarget(const Editor &editor, size_t count) const;
    size_t FindWantCol(const Editor &editor, Position target) const;
    void MoveCursor(Editor &editor, size_t count) const;

    virtual ~Motion() = default;

protected:
    enum class Step { k_InLine, k_LineEnd, k_NextLine, k_Blocked };

    static Step StepForward(const Buffer &buffer, Position &p);
    static bool StepBackward(const Buffer &buffer, Position &p);
    static size_t FindRowBelow(const Editor &editor, size_t n);
    static bool CanMoveDown(const Editor &editor, size_t n);
    static size_t FindFirstNonBlank(const Buffer &buffer, size_t row);

private:
    virtual Position DoFindTarget(const Editor &editor, size_t count) const = 0;
    virtual Position DoFindOperatorTarget(const Editor &editor, size_t count) const;
    virtual bool DoHasTarget(const Editor &editor, size_t count) const;
    virtual size_t DoFindWantCol(const Editor &editor, Position target) const;

    MotionKind m_Kind;
};

class LeftMotion : public Motion {
public:
    LeftMotion();

private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;
};

class RightMotion : public Motion {
public:
    RightMotion();

private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;
};

class VerticalMotion : public Motion {
public:
    VerticalMotion();

protected:
    static Position FindTargetInRow(const Editor &editor, size_t row);

private:
    size_t DoFindWantCol(const Editor &editor, Position target) const override;
};

class DownMotion : public VerticalMotion {
private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;
    bool DoHasTarget(const Editor &editor, size_t count) const override;
};

class UpMotion : public VerticalMotion {
private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;
    bool DoHasTarget(const Editor &editor, size_t count) const override;
};

class LineStartMotion : public Motion {
public:
    LineStartMotion();

private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;
};

class FirstNonBlankMotion : public Motion {
public:
    FirstNonBlankMotion();

private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;
};

class WordMotion : public Motion {
public:
    explicit WordMotion(MotionKind kind);

protected:
    enum class CharClass { k_Blank, k_Punctuation, k_Keyword };

    static CharClass GetCharClass(const Buffer &buffer, Position p);
    static Position FindWordStart(const Editor &editor, size_t count, bool stopAtLineEnd);
    static Position FindWordEnd(const Editor &editor, size_t count, bool stopAtWordEnd);

private:
    static bool ShouldStop(Step step, bool stopAtLineEnd);
};

class WordForwardMotion : public WordMotion {
public:
    WordForwardMotion();

private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;
    Position DoFindOperatorTarget(const Editor &editor, size_t count) const override;
};

class WordBackwardMotion : public WordMotion {
public:
    WordBackwardMotion();

private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;
};

class WordEndMotion : public WordMotion {
public:
    WordEndMotion();

private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;
};

class ChangeWordMotion : public WordMotion {
public:
    ChangeWordMotion();

private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;
};

class FindCharMotion : public Motion {
public:
    FindCharMotion(MotionKind kind, std::string c);

private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;
    bool DoHasTarget(const Editor &editor, size_t count) const override;
    size_t FindCol(const Editor &editor, size_t count) const;

    virtual size_t DoFindNext(const std::string &line, size_t col, const std::string &c) const = 0;

    std::string m_Char;
};

class FindCharForwardMotion : public FindCharMotion {
public:
    explicit FindCharForwardMotion(std::string c);

private:
    size_t DoFindNext(const std::string &line, size_t col, const std::string &c) const override;
};

class FindCharBackwardMotion : public FindCharMotion {
public:
    explicit FindCharBackwardMotion(std::string c);

private:
    size_t DoFindNext(const std::string &line, size_t col, const std::string &c) const override;
};

class MatchBracketMotion : public Motion {
public:
    MatchBracketMotion();

private:
    static constexpr std::string_view k_Brackets = "([{)]}";

    Position DoFindTarget(const Editor &editor, size_t count) const override;
    bool DoHasTarget(const Editor &editor, size_t count) const override;

    static Position FindMatch(const Editor &editor);
};

class CurrentLineMotion : public Motion {
public:
    CurrentLineMotion();

private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;
    bool DoHasTarget(const Editor &editor, size_t count) const override;
};

class GoToLineMotion : public Motion {
public:
    explicit GoToLineMotion(bool toLastLine = false);

private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;

    bool m_ToLastLine;
};

class LineEndMotion : public Motion {
public:
    LineEndMotion();

private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;
    bool DoHasTarget(const Editor &editor, size_t count) const override;
    size_t DoFindWantCol(const Editor &editor, Position target) const override;
};

class SearchMotion : public Motion {
public:
    explicit SearchMotion(SearchDirection direction);

    bool IsForward(const Editor &editor) const;

private:
    Position DoFindTarget(const Editor &editor, size_t count) const override;
    bool DoHasTarget(const Editor &editor, size_t count) const override;
    bool FindMatch(const Editor &editor, size_t count, Position &p) const;

    static bool FindForward(const Buffer &buffer, const std::string &pattern, Position &p);
    static bool FindBackward(const Buffer &buffer, const std::string &pattern, Position &p);

    SearchDirection m_Direction;
};

} // namespace Nib

#endif
