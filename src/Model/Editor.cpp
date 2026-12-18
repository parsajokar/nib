#include "Model/Editor.h"
#include "Model/Buffer.h"
#include "Model/Position.h"
#include "Model/Utf8.h"

#include <algorithm>
#include <string>
#include <system_error>

namespace Nib {

Editor::Editor(const std::vector<std::filesystem::path> &filenames):
    m_Status{*this},
    m_Documents{*this, m_Status, filenames},
    m_CommandLine{*this}
{
    if (!filenames.empty() && m_Status.GetMessage().empty()) {
        ShowDocumentInfo();
    }
}

Document &Editor::GetDocument()
{
    return m_Documents.GetCurrent();
}

const Document &Editor::GetDocument() const
{
    return m_Documents.GetCurrent();
}

const DocumentManager &Editor::GetDocuments() const
{
    return m_Documents;
}

const Document *Editor::FindUnsavedDocument() const
{
    return m_Documents.FindUnsaved();
}

InsertSession &Editor::GetInsertSession()
{
    return m_Insert;
}

ReplaceSession &Editor::GetReplaceSession()
{
    return m_Replace;
}

CommandLine &Editor::GetCommandLine()
{
    return m_CommandLine;
}

const CommandLine &Editor::GetCommandLine() const
{
    return m_CommandLine;
}

StatusLine &Editor::GetStatusLine()
{
    return m_Status;
}

const StatusLine &Editor::GetStatusLine() const
{
    return m_Status;
}

Registers &Editor::GetRegisters()
{
    return m_Registers;
}

LastSearch &Editor::GetLastSearch()
{
    return m_Search;
}

const LastSearch &Editor::GetLastSearch() const
{
    return m_Search;
}

EditMode Editor::GetMode() const
{
    return m_Mode;
}

bool Editor::IsVisual() const
{
    return m_Mode == EditMode::k_Visual || m_Mode == EditMode::k_VisualLine || m_Mode == EditMode::k_VisualBlock;
}

Editor::Selection Editor::GetSelection() const
{
    const Buffer &buffer = GetDocument().GetBuffer();
    Position first = std::min(m_VisualAnchor, GetDocument().GetCursor());
    Position last = std::max(m_VisualAnchor, GetDocument().GetCursor());
    if (m_Mode == EditMode::k_VisualLine) {
        return {{first.row, 0}, {last.row + 1, 0}, true};
    }

    const std::string &line = buffer.GetLine(last.row);
    if (last.col < line.size()) {
        return {first, {last.row, Utf8::FindNextChar(line, last.col)}, false};
    }

    if (last.row + 1 < buffer.GetLineCount()) {
        return {first, {last.row + 1, 0}, false};
    }

    return {first, {last.row, line.size()}, false};
}

Editor::Block Editor::GetBlock() const
{
    const Buffer &buffer = GetDocument().GetBuffer();
    Position cursor = GetDocument().GetCursor();
    std::pair<size_t, size_t> anchorColumns = FindCharColumns(buffer.GetLine(m_VisualAnchor.row), m_VisualAnchor.col);
    std::pair<size_t, size_t> cursorColumns = FindCharColumns(buffer.GetLine(cursor.row), cursor.col);

    return {
        std::min(m_VisualAnchor.row, cursor.row),
        std::max(m_VisualAnchor.row, cursor.row),
        std::min(anchorColumns.first, cursorColumns.first),
        std::max(anchorColumns.second, cursorColumns.second),
        GetDocument().GetWantCol() == Document::k_EndOfLine
    };
}

bool Editor::IsQuitting() const
{
    return m_Quit;
}

bool Editor::IsPicking() const
{
    return m_Picking;
}

void Editor::EnterInsert(size_t count)
{
    StartInsert(count, false);
}

void Editor::OpenLineBelow(size_t count)
{
    StartInsert(count, true);

    size_t row = GetDocument().GetCursor().row;
    std::string indent = GetDocument().GetBuffer().GetIndent(row);
    Position end = GetDocument().InsertText(GetDocument().GetBuffer().GetLineEnd(row), "\n");
    GetDocument().MoveCursor(end, 0);
    m_Insert.Indent(indent);
}

void Editor::OpenLineAbove(size_t count)
{
    StartInsert(count, true);

    size_t row = GetDocument().GetCursor().row;
    std::string indent = GetDocument().GetBuffer().GetIndent(row);
    GetDocument().InsertText({row, 0}, "\n");
    GetDocument().MoveCursor({row, 0}, 0);
    m_Insert.Indent(indent);
}

void Editor::EnterReplace(size_t count)
{
    m_Status.ClearMessage();
    m_Mode = EditMode::k_Replace;
    m_Replace.Start(GetDocument(), count);
    GetDocument().StartTyping();

    NotifyObservers();
}

void Editor::EnterNormal()
{
    std::string typed = m_Insert.GetTyped();
    bool blockInsert = m_Mode == EditMode::k_Insert && m_BlockInsert.active;
    if (m_Mode == EditMode::k_Insert) {
        m_Insert.Finish();
    }

    if (m_Mode == EditMode::k_Replace) {
        m_Replace.Finish();
    }

    if (IsVisual()) {
        m_LastVisuals[GetDocument().GetId()] = {m_VisualAnchor, GetDocument().GetCursor(), m_Mode};
    }

    m_Status.ClearMessage();
    m_Mode = EditMode::k_Normal;
    GetDocument().StopTyping();
    if (blockInsert) {
        FinishBlockInsert(typed);
    }

    NotifyObservers();
}

void Editor::EnterVisual(EditMode mode)
{
    if (!IsVisual()) {
        m_VisualAnchor = GetDocument().GetCursor();
    }

    m_Status.ClearMessage();
    m_Mode = mode;

    NotifyObservers();
}

void Editor::SwapVisualEnds()
{
    Position cursor = GetDocument().GetCursor();
    GetDocument().MoveCursor(m_VisualAnchor, m_VisualAnchor.col);
    m_VisualAnchor = cursor;
}

void Editor::SwapBlockSides()
{
    const Buffer &buffer = GetDocument().GetBuffer();
    Position cursor = GetDocument().GetCursor();
    const std::string &cursorLine = buffer.GetLine(cursor.row);
    const std::string &anchorLine = buffer.GetLine(m_VisualAnchor.row);
    size_t cursorColumn = Utf8::ComputeColumns(cursorLine, cursor.col);
    size_t anchorColumn = Utf8::ComputeColumns(anchorLine, m_VisualAnchor.col);

    m_VisualAnchor.col = std::min(Utf8::FindColAtColumn(anchorLine, cursorColumn), buffer.GetLastCol(m_VisualAnchor.row));
    cursor.col = std::min(Utf8::FindColAtColumn(cursorLine, anchorColumn), buffer.GetLastCol(cursor.row));
    GetDocument().MoveCursor(cursor, cursor.col);
}

void Editor::ReselectVisual()
{
    auto it = m_LastVisuals.find(GetDocument().GetId());
    if (it == m_LastVisuals.end()) {
        m_Status.ShowMessage("No previous visual selection");
        ReportFailure();
        return;
    }

    m_VisualAnchor = ClampToBuffer(it->second.anchor);
    Position cursor = ClampToBuffer(it->second.cursor);
    m_Status.ClearMessage();
    m_Mode = it->second.mode;
    GetDocument().MoveCursor(cursor, cursor.col);

    NotifyObservers();
}

void Editor::StartBlockInsert(size_t lastRow, size_t column, bool toLineEnd, bool pad)
{
    m_BlockInsert = {true, GetDocument().GetCursor(), lastRow, column, toLineEnd, pad};
}

void Editor::EnterCommandLine(char prefix)
{
    m_Mode = EditMode::k_CommandLine;
    m_CommandLine.Open(prefix);

    NotifyObservers();
}

std::string Editor::LeaveCommandLine()
{
    m_Status.ClearMessage();
    m_Mode = EditMode::k_Normal;
    std::string typed = m_CommandLine.Close();

    NotifyObservers();

    return typed;
}

void Editor::Quit()
{
    m_Quit = true;
}

bool Editor::OpenDocument(const std::filesystem::path &filename)
{
    if (!m_Documents.Open(filename)) {
        return false;
    }

    ShowDocumentInfo();

    NotifyObservers();

    return true;
}

void Editor::SwitchToNextDocument(size_t count)
{
    m_Documents.SwitchToNext(count);
    ShowDocumentInfo();

    NotifyObservers();
}

void Editor::SwitchToPreviousDocument(size_t count)
{
    m_Documents.SwitchToPrevious(count);
    ShowDocumentInfo();

    NotifyObservers();
}

void Editor::CloseDocument()
{
    const Document &document = GetDocument();
    if (document.GetBuffer().IsModified() && !m_ClosePending) {
        const std::filesystem::path &filename = document.GetFilename();
        std::string name = filename.empty() ? "[No Name]" : "\"" + filename.string() + "\"";
        m_ClosePending = true;
        m_Status.ShowMessage(name + " has unsaved changes, press Ctrl-W again to discard");
        return;
    }

    m_ClosePending = false;
    if (m_Documents.GetCount() == 1) {
        Quit();
        return;
    }

    m_Documents.CloseCurrent();
    ShowDocumentInfo();

    NotifyObservers();
}

void Editor::CancelClose()
{
    m_ClosePending = false;
}

void Editor::ToggleSplitView()
{
    if (m_Picking) {
        CancelPicking();
        return;
    }

    if (m_Documents.IsCurrentMerged()) {
        m_Documents.UnmergeCurrent();
        NotifyObservers();
        return;
    }

    if (m_Documents.FindMergeTargets().empty()) {
        m_Status.ShowMessage("No tab to merge with");
        ReportFailure();
        return;
    }

    m_Picking = true;
    m_Status.ShowMessage("Press a tab's number to merge it into this tab");
}

void Editor::MergeWithTab(size_t number)
{
    m_Picking = false;

    std::vector<size_t> targets = m_Documents.FindMergeTargets();
    size_t index = number == 0 ? 9 : number - 1;
    if (index >= targets.size()) {
        m_Status.ShowMessage("No tab numbered " + std::to_string(number));
        ReportFailure();
        return;
    }

    m_Documents.MergeCurrentWith(targets[index]);
    m_Status.ClearMessage();
}

void Editor::CancelPicking()
{
    if (!m_Picking) {
        return;
    }

    m_Picking = false;
    m_Status.ClearMessage();
}

void Editor::ReportFailure()
{
    m_Failed = true;
}

bool Editor::HasFailed() const
{
    return m_Failed;
}

bool Editor::TakeFailure()
{
    bool failed = m_Failed;
    m_Failed = false;

    return failed;
}

std::pair<size_t, size_t> Editor::FindBlockBytes(const Block &block, const std::string &line)
{
    size_t start = Utf8::FindByteAtColumn(line, block.left);
    size_t end = block.toLineEnd ? line.size() : Utf8::FindByteAtColumn(line, block.right);

    return {start, std::max(start, end)};
}

void Editor::StartInsert(size_t count, bool opensLine)
{
    m_Status.ClearMessage();
    m_Mode = EditMode::k_Insert;
    m_Insert.Start(GetDocument(), count, opensLine);
    GetDocument().StartTyping();

    NotifyObservers();
}

Position Editor::ClampToBuffer(Position p) const
{
    const Buffer &buffer = GetDocument().GetBuffer();
    p.row = std::min(p.row, buffer.GetLineCount() - 1);
    p.col = std::min(p.col, buffer.GetLastCol(p.row));

    return p;
}

void Editor::FinishBlockInsert(const std::string &typed)
{
    m_BlockInsert.active = false;
    if (typed.empty() || typed.find('\n') != std::string::npos) {
        return;
    }

    Document &document = GetDocument();
    for (size_t row = m_BlockInsert.start.row + 1; row <= m_BlockInsert.lastRow; ++row) {
        if (m_BlockInsert.toLineEnd) {
            document.InsertText(document.GetBuffer().GetLineEnd(row), typed);
        } else {
            document.InsertAtColumn(row, m_BlockInsert.column, typed, m_BlockInsert.pad);
        }
    }

    document.MoveCursor(m_BlockInsert.start, m_BlockInsert.start.col);
}

std::pair<size_t, size_t> Editor::FindCharColumns(const std::string &line, size_t col)
{
    size_t start = Utf8::ComputeColumns(line, col);
    size_t end = col < line.size() ? Utf8::ComputeColumns(line, Utf8::FindNextChar(line, col)) : start + 1;

    return {start, end};
}

void Editor::ShowDocumentInfo()
{
    const std::filesystem::path &filename = GetDocument().GetFilename();
    std::string message = filename.empty() ? "[No Name]" : "\"" + filename.string() + "\"";
    std::error_code error;
    if (!filename.empty() && !std::filesystem::exists(filename, error)) {
        message += " [New File]";
    }

    if (GetDocument().IsReadOnly()) {
        message += " [readonly]";
    }

    if (m_Documents.GetCount() > 1) {
        message += " [" + std::to_string(m_Documents.GetCurrentIndex() + 1) + "/" + std::to_string(m_Documents.GetCount()) + "]";
    }

    m_Status.ShowMessage(message);
}

} // namespace Nib
