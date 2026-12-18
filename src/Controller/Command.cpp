#include "Controller/Command.h"
#include "Model/Buffer.h"
#include "Model/Document.h"
#include "Model/Registers.h"
#include "Model/StatusLine.h"
#include "Model/Utf8.h"

#include <algorithm>
#include <string>
#include <utility>

namespace Nib {

void Command::Execute(Editor &editor, size_t count)
{
    DoExecute(editor, count);
}

bool Command::IsRecordable() const
{
    return DoIsRecordable();
}

bool Command::IsRepeatable() const
{
    return DoIsRepeatable();
}

bool Command::IsMovement() const
{
    return DoIsMovement();
}

bool Command::DoIsRecordable() const
{
    return true;
}

bool Command::DoIsRepeatable() const
{
    return false;
}

bool Command::DoIsMovement() const
{
    return false;
}

MotionCommand::MotionCommand(std::unique_ptr<Motion> motion):
    m_Motion{std::move(motion)}
{
}

void MotionCommand::DoExecute(Editor &editor, size_t count)
{
    if (!m_Motion->HasTarget(editor, count)) {
        editor.ReportFailure();
        return;
    }

    m_Motion->MoveCursor(editor, count);
}

bool MotionCommand::DoIsMovement() const
{
    return true;
}

InsertCommand::InsertCommand(InsertPlace place):
    m_Place{place}
{
}

void InsertCommand::DoExecute(Editor &editor, size_t count)
{
    switch (m_Place) {
    case InsertPlace::k_BeforeCursor:
        editor.EnterInsert(count);
        break;

    case InsertPlace::k_AfterCursor:
        editor.EnterInsert(count);
        RightMotion{}.MoveCursor(editor, 1);
        break;

    case InsertPlace::k_LineStart:
        editor.EnterInsert(count);
        MoveCursorToFirstNonBlank(editor);
        break;

    case InsertPlace::k_LineEnd:
        editor.EnterInsert(count);
        MoveCursorPastLineEnd(editor);
        break;

    case InsertPlace::k_LineBelow:
        editor.OpenLineBelow(count);
        break;

    case InsertPlace::k_LineAbove:
        editor.OpenLineAbove(count);
        break;
    }
}

bool InsertCommand::DoIsRepeatable() const
{
    return true;
}

void InsertCommand::MoveCursorToFirstNonBlank(Editor &editor)
{
    Document &document = editor.GetDocument();
    size_t row = document.GetCursor().row;
    size_t col = document.GetBuffer().GetFirstNonBlank(row);
    document.MoveCursor({row, col}, col);
}

void InsertCommand::MoveCursorPastLineEnd(Editor &editor)
{
    Document &document = editor.GetDocument();
    document.MoveCursor(document.GetBuffer().GetLineEnd(document.GetCursor().row), Document::k_EndOfLine);
}

OperatorCommand::OperatorCommand(std::unique_ptr<Operator> op, std::unique_ptr<Motion> motion):
    m_Operator{std::move(op)},
    m_Motion{std::move(motion)}
{
}

void OperatorCommand::DoExecute(Editor &editor, size_t count)
{
    const Document &document = editor.GetDocument();
    if (!m_Motion->HasTarget(editor, count)) {
        editor.ReportFailure();
        return;
    }

    const Buffer &buffer = document.GetBuffer();
    MotionKind kind = m_Motion->GetKind();
    Position from = document.GetCursor();
    Position to = m_Motion->FindOperatorTarget(editor, count);
    if (to < from) {
        std::swap(from, to);
    }

    bool linewise = kind == MotionKind::k_Linewise;
    if (kind == MotionKind::k_Exclusive && to.col == 0 && to.row > from.row) {
        --to.row;
        linewise = from.col <= buffer.GetFirstNonBlank(from.row);
        if (!linewise) {
            to = buffer.GetLineEnd(to.row);
        }
    }

    if (kind == MotionKind::k_Inclusive) {
        to.col = Utf8::FindNextChar(buffer.GetLine(to.row), to.col);
    }

    m_Operator->Apply(editor, {linewise ? RegionKind::k_Linewise : RegionKind::k_Charwise, from, to});
}

bool OperatorCommand::DoIsRepeatable() const
{
    return m_Operator->IsRepeatable();
}

PasteCommand::PasteCommand(PastePlace place):
    m_Place{place}
{
}

void PasteCommand::DoExecute(Editor &editor, size_t count)
{
    Document &document = editor.GetDocument();
    const Registers &registers = editor.GetRegisters();
    if (registers.GetText().empty()) {
        editor.GetStatusLine().ShowMessage("Nothing in register");
        editor.ReportFailure();
        return;
    }

    std::string text;
    for (size_t i = 0; i < count; ++i) {
        text += registers.GetText();
    }

    Position cur = document.GetCursor();
    if (registers.GetKind() == RegionKind::k_Block) {
        PasteBlock(editor, count);
        return;
    }

    if (registers.GetKind() == RegionKind::k_Linewise) {
        document.InsertLines(m_Place == PastePlace::k_AfterCursor ? cur.row + 1 : cur.row, text);
        FirstNonBlankMotion{}.MoveCursor(editor, 1);
        return;
    }

    if (m_Place == PastePlace::k_AfterCursor && !document.GetBuffer().GetLine(cur.row).empty()) {
        cur.col = Utf8::FindNextChar(document.GetBuffer().GetLine(cur.row), cur.col);
    }

    Position end = document.InsertText(cur, text);
    if (cur.row == end.row) {
        size_t col = Utf8::FindPrevChar(document.GetBuffer().GetLine(end.row), end.col);
        document.MoveCursor({end.row, col}, col);
    } else {
        document.MoveCursor(cur, cur.col);
    }
}

void PasteCommand::PasteBlock(Editor &editor, size_t count)
{
    Document &document = editor.GetDocument();
    Position cur = document.GetCursor();
    const std::string &line = document.GetBuffer().GetLine(cur.row);
    size_t column = Utf8::ComputeColumns(line, cur.col);
    if (m_Place == PastePlace::k_AfterCursor && !line.empty()) {
        column = Utf8::ComputeColumns(line, Utf8::FindNextChar(line, cur.col));
    }

    std::string text;
    const std::string &stored = editor.GetRegisters().GetText();
    for (size_t start = 0; start <= stored.size();) {
        size_t end = std::min(stored.find('\n', start), stored.size());
        for (size_t i = 0; i < count; ++i) {
            text += stored.substr(start, end - start);
        }

        if (end < stored.size()) {
            text += "\n";
        }

        start = end + 1;
    }

    document.InsertBlock(cur.row, column, text);
    size_t col = Utf8::FindByteAtColumn(document.GetBuffer().GetLine(cur.row), column);
    document.MoveCursor({cur.row, col}, col);
}

bool PasteCommand::DoIsRepeatable() const
{
    return true;
}

void UndoCommand::DoExecute(Editor &editor, size_t count)
{
    StatusLine &status = editor.GetStatusLine();
    status.ClearMessage();
    if (!editor.GetDocument().Undo(count)) {
        status.ShowMessage("Cannot undo further");
        editor.ReportFailure();
    }
}

void RedoCommand::DoExecute(Editor &editor, size_t count)
{
    StatusLine &status = editor.GetStatusLine();
    status.ClearMessage();
    if (!editor.GetDocument().Redo(count)) {
        status.ShowMessage("Cannot redo further");
        editor.ReportFailure();
    }
}

ReplaceCommand::ReplaceCommand(std::string c):
    m_Char{std::move(c)}
{
}

void ReplaceCommand::DoExecute(Editor &editor, size_t count)
{
    Document &document = editor.GetDocument();
    Position cur = document.GetCursor();
    const std::string &line = document.GetBuffer().GetLine(cur.row);
    size_t last = cur.col;
    for (size_t i = 0; i < count; ++i) {
        if (last >= line.size()) {
            editor.ReportFailure();
            return;
        }

        last = Utf8::FindNextChar(line, last);
    }

    std::string text;
    for (size_t i = 0; i < (m_Char == "\n" ? 1 : count); ++i) {
        text += m_Char;
    }

    document.EraseText(cur, {cur.row, last});
    Position end = document.InsertText(cur, text);
    if (m_Char == "\n") {
        document.MoveCursor(end, 0);
    } else {
        size_t col = end.col - m_Char.size();
        document.MoveCursor({end.row, col}, col);
    }
}

bool ReplaceCommand::DoIsRepeatable() const
{
    return true;
}

void ReplaceModeCommand::DoExecute(Editor &editor, size_t count)
{
    editor.EnterReplace(count);
}

bool ReplaceModeCommand::DoIsRepeatable() const
{
    return true;
}

void JoinCommand::DoExecute(Editor &editor, size_t count)
{
    Document &document = editor.GetDocument();
    size_t available = document.GetBuffer().GetLineCount() - document.GetCursor().row;
    if (available < 2) {
        editor.ReportFailure();
        return;
    }

    document.JoinLines(std::min(std::max<size_t>(count, 2), available));
}

bool JoinCommand::DoIsRepeatable() const
{
    return true;
}

void FileInfoCommand::DoExecute(Editor &editor, size_t)
{
    const Document &document = editor.GetDocument();
    const Buffer &buffer = document.GetBuffer();
    size_t lines = buffer.GetLineCount();
    std::string name = document.GetFilename().empty() ? "[No Name]" : document.GetFilename().string();

    std::string message = "\"" + name + "\"";
    if (buffer.IsModified()) {
        message += " [Modified]";
    }

    if (document.IsReadOnly()) {
        message += " [readonly]";
    }

    message += " " + std::to_string(lines) + (lines == 1 ? " line" : " lines");
    message += " --" + std::to_string((document.GetCursor().row + 1) * 100 / lines) + "%--";

    editor.GetStatusLine().ShowMessage(message);
}

bool FileInfoCommand::DoIsRecordable() const
{
    return false;
}

SwitchFileCommand::SwitchFileCommand(FileDirection direction):
    m_Direction{direction}
{
}

void SwitchFileCommand::DoExecute(Editor &editor, size_t count)
{
    if (m_Direction == FileDirection::k_Next) {
        editor.SwitchToNextDocument(count);
    } else {
        editor.SwitchToPreviousDocument(count);
    }
}

void CloseFileCommand::DoExecute(Editor &editor, size_t)
{
    editor.CloseDocument();
}

VisualCommand::VisualCommand(EditMode mode):
    m_Mode{mode}
{
}

void VisualCommand::DoExecute(Editor &editor, size_t)
{
    editor.EnterVisual(m_Mode);
}

void ReselectCommand::DoExecute(Editor &editor, size_t)
{
    editor.ReselectVisual();
}

void SplitViewCommand::DoExecute(Editor &editor, size_t)
{
    editor.ToggleSplitView();
}

RecordCommand::RecordCommand(KeyStream &keys, Key reg):
    m_Keys{keys},
    m_Register{reg}
{
}

void RecordCommand::DoExecute(Editor &editor, size_t)
{
    if (!m_Keys.StartRecording(m_Register)) {
        editor.ReportFailure();
        return;
    }

    editor.GetStatusLine().ShowRecording(static_cast<char>(m_Register));
}

bool RecordCommand::DoIsRecordable() const
{
    return false;
}

StopRecordingCommand::StopRecordingCommand(KeyStream &keys):
    m_Keys{keys}
{
}

void StopRecordingCommand::DoExecute(Editor &editor, size_t)
{
    m_Keys.StopRecording();
    editor.GetStatusLine().HideRecording();
}

bool StopRecordingCommand::DoIsRecordable() const
{
    return false;
}

MacroCommand::MacroCommand(KeyStream &keys, Key reg):
    m_Keys{keys},
    m_Register{reg}
{
}

void MacroCommand::DoExecute(Editor &editor, size_t count)
{
    if (!m_Keys.Play(m_Register, count)) {
        editor.ReportFailure();
    }
}

SearchCommand::SearchCommand(SearchDirection direction):
    m_Direction{direction}
{
}

void SearchCommand::DoExecute(Editor &editor, size_t count)
{
    const Document &document = editor.GetDocument();
    const std::string &pattern = editor.GetLastSearch().GetPattern();
    if (pattern.empty()) {
        editor.GetStatusLine().ShowMessage("No previous search pattern");
        editor.ReportFailure();
        return;
    }

    editor.GetLastSearch().ShowHighlight();
    SearchMotion motion{m_Direction};
    if (!motion.HasTarget(editor, count)) {
        editor.GetStatusLine().ShowMessage("Pattern not found: " + pattern);
        editor.ReportFailure();
        return;
    }

    Position from = document.GetCursor();
    motion.MoveCursor(editor, count);

    Position to = document.GetCursor();
    if (motion.IsForward(editor)) {
        editor.GetStatusLine().ShowMessage(to <= from ? "search hit BOTTOM, continuing at TOP" : "/" + pattern);
    } else {
        editor.GetStatusLine().ShowMessage(to >= from ? "search hit TOP, continuing at BOTTOM" : "?" + pattern);
    }
}

bool SearchCommand::DoIsMovement() const
{
    return true;
}

PageCommand::PageCommand(Viewport &viewport, ScrollDirection direction):
    m_Viewport{viewport},
    m_Direction{direction}
{
}

void PageCommand::DoExecute(Editor &editor, size_t count)
{
    size_t last = editor.GetDocument().GetBuffer().GetLineCount() - 1;
    size_t height = m_Viewport.GetHeight();
    size_t page = height > 2 ? height - 2 : 1;
    size_t top = std::min(m_Viewport.GetTop(), last);
    bool down = m_Direction == ScrollDirection::k_Down;
    if (down ? top == last : top == 0) {
        editor.ReportFailure();
        return;
    }

    for (size_t i = 0; i < count; ++i) {
        if (down) {
            top = top + height - 1 >= last ? last : top + page;
        } else {
            top = top > page ? top - page : 0;
        }
    }

    m_Viewport.ScrollTo(top);
    size_t row = down ? top : std::min(top + height - 1, last);
    GoToLineMotion{}.MoveCursor(editor, row + 1);
}

bool PageCommand::DoIsMovement() const
{
    return true;
}

HalfPageCommand::HalfPageCommand(Viewport &viewport, ScrollDirection direction, bool hasCount):
    m_Viewport{viewport},
    m_Direction{direction},
    m_HasCount{hasCount}
{
}

void HalfPageCommand::DoExecute(Editor &editor, size_t count)
{
    const Document &document = editor.GetDocument();
    if (m_HasCount) {
        m_Viewport.SetScrollAmount(count);
    }

    size_t lines = document.GetBuffer().GetLineCount();
    size_t amount = m_Viewport.GetScrollAmount();
    size_t top = m_Viewport.GetTop();
    size_t row = document.GetCursor().row;
    bool down = m_Direction == ScrollDirection::k_Down;
    if (down ? row + 1 == lines : row == 0) {
        editor.ReportFailure();
        return;
    }

    if (down) {
        size_t height = m_Viewport.GetHeight();
        size_t maxTop = lines > height ? lines - height : 0;
        top = std::max(top, std::min(top + amount, maxTop));
        row = std::min(row + amount, lines - 1);
    } else {
        top = top > amount ? top - amount : 0;
        row = row > amount ? row - amount : 0;
    }

    m_Viewport.ScrollTo(top);
    GoToLineMotion{}.MoveCursor(editor, row + 1);
}

bool HalfPageCommand::DoIsMovement() const
{
    return true;
}

RepeatCommand::RepeatCommand(KeyStream &keys, bool hasCount):
    m_Keys{keys},
    m_HasCount{hasCount}
{
}

void RepeatCommand::DoExecute(Editor &editor, size_t count)
{
    if (!m_Keys.PlayChange(m_HasCount ? count : m_Keys.GetChangeCount())) {
        editor.ReportFailure();
    }
}

CommandLineCommand::CommandLineCommand(char prefix):
    m_Prefix{prefix}
{
}

void CommandLineCommand::DoExecute(Editor &editor, size_t)
{
    editor.EnterCommandLine(m_Prefix);
}

} // namespace Nib
