#ifndef COMMAND_H
#define COMMAND_H

#include "Controller/KeyStream.h"
#include "Controller/Motion.h"
#include "Controller/Operators.h"
#include "Model/Editor.h"
#include "Model/Keys.h"
#include "Model/Position.h"
#include "View/Viewport.h"

#include <cstddef>
#include <memory>
#include <string>

namespace Nib {

class Command {
public:
    void Execute(Editor &editor, size_t count);
    bool IsRecordable() const;
    bool IsRepeatable() const;
    bool IsMovement() const;

    virtual ~Command() = default;

private:
    virtual void DoExecute(Editor &editor, size_t count) = 0;
    virtual bool DoIsRecordable() const;
    virtual bool DoIsRepeatable() const;
    virtual bool DoIsMovement() const;
};

class MotionCommand : public Command {
public:
    explicit MotionCommand(std::unique_ptr<Motion> motion);

private:
    void DoExecute(Editor &editor, size_t count) override;
    bool DoIsMovement() const override;

    std::unique_ptr<Motion> m_Motion;
};

enum class InsertPlace { k_BeforeCursor, k_AfterCursor, k_LineStart, k_LineEnd, k_LineBelow, k_LineAbove };

class InsertCommand : public Command {
public:
    explicit InsertCommand(InsertPlace place);

private:
    void DoExecute(Editor &editor, size_t count) override;
    bool DoIsRepeatable() const override;

    static void MoveCursorToFirstNonBlank(Editor &editor);
    static void MoveCursorPastLineEnd(Editor &editor);

    InsertPlace m_Place;
};

class OperatorCommand : public Command {
public:
    OperatorCommand(std::unique_ptr<Operator> op, std::unique_ptr<Motion> motion);

private:
    void DoExecute(Editor &editor, size_t count) override;
    bool DoIsRepeatable() const override;

    std::unique_ptr<Operator> m_Operator;
    std::unique_ptr<Motion> m_Motion;
};

enum class PastePlace { k_AfterCursor, k_BeforeCursor };

class PasteCommand : public Command {
public:
    explicit PasteCommand(PastePlace place);

private:
    void DoExecute(Editor &editor, size_t count) override;
    bool DoIsRepeatable() const override;
    void PasteBlock(Editor &editor, size_t count);

    PastePlace m_Place;
};

class UndoCommand : public Command {
private:
    void DoExecute(Editor &editor, size_t count) override;
};

class RedoCommand : public Command {
private:
    void DoExecute(Editor &editor, size_t count) override;
};

class ReplaceCommand : public Command {
public:
    explicit ReplaceCommand(std::string c);

private:
    void DoExecute(Editor &editor, size_t count) override;
    bool DoIsRepeatable() const override;

    std::string m_Char;
};

class ReplaceModeCommand : public Command {
private:
    void DoExecute(Editor &editor, size_t count) override;
    bool DoIsRepeatable() const override;
};

class JoinCommand : public Command {
private:
    void DoExecute(Editor &editor, size_t count) override;
    bool DoIsRepeatable() const override;
};

class FileInfoCommand : public Command {
private:
    void DoExecute(Editor &editor, size_t count) override;
    bool DoIsRecordable() const override;
};

enum class FileDirection { k_Next, k_Previous };

class SwitchFileCommand : public Command {
public:
    explicit SwitchFileCommand(FileDirection direction);

private:
    void DoExecute(Editor &editor, size_t count) override;

    FileDirection m_Direction;
};

class CloseFileCommand : public Command {
private:
    void DoExecute(Editor &editor, size_t count) override;
};

class VisualCommand : public Command {
public:
    explicit VisualCommand(EditMode mode);

private:
    void DoExecute(Editor &editor, size_t count) override;

    EditMode m_Mode;
};

class ReselectCommand : public Command {
private:
    void DoExecute(Editor &editor, size_t count) override;
};

class SplitViewCommand : public Command {
private:
    void DoExecute(Editor &editor, size_t count) override;
};

class RecordCommand : public Command {
public:
    RecordCommand(KeyStream &keys, Key reg);

private:
    void DoExecute(Editor &editor, size_t count) override;
    bool DoIsRecordable() const override;

    KeyStream &m_Keys;
    Key m_Register;
};

class StopRecordingCommand : public Command {
public:
    explicit StopRecordingCommand(KeyStream &keys);

private:
    void DoExecute(Editor &editor, size_t count) override;
    bool DoIsRecordable() const override;

    KeyStream &m_Keys;
};

class MacroCommand : public Command {
public:
    MacroCommand(KeyStream &keys, Key reg);

private:
    void DoExecute(Editor &editor, size_t count) override;

    KeyStream &m_Keys;
    Key m_Register;
};

class SearchCommand : public Command {
public:
    explicit SearchCommand(SearchDirection direction);

private:
    void DoExecute(Editor &editor, size_t count) override;
    bool DoIsMovement() const override;

    SearchDirection m_Direction;
};

enum class ScrollDirection { k_Down, k_Up };

class PageCommand : public Command {
public:
    PageCommand(Viewport &viewport, ScrollDirection direction);

private:
    void DoExecute(Editor &editor, size_t count) override;
    bool DoIsMovement() const override;

    Viewport &m_Viewport;
    ScrollDirection m_Direction;
};

class HalfPageCommand : public Command {
public:
    HalfPageCommand(Viewport &viewport, ScrollDirection direction, bool hasCount);

private:
    void DoExecute(Editor &editor, size_t count) override;
    bool DoIsMovement() const override;

    Viewport &m_Viewport;
    ScrollDirection m_Direction;
    bool m_HasCount;
};

class RepeatCommand : public Command {
public:
    RepeatCommand(KeyStream &keys, bool hasCount);

private:
    void DoExecute(Editor &editor, size_t count) override;

    KeyStream &m_Keys;
    bool m_HasCount;
};

class CommandLineCommand : public Command {
public:
    explicit CommandLineCommand(char prefix);

private:
    void DoExecute(Editor &editor, size_t count) override;

    char m_Prefix;
};

} // namespace Nib

#endif
