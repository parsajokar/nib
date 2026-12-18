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
    return m_Mode == EditMode::k_Visual || m_Mode == EditMode::k_VisualLine;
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
    if (m_Mode == EditMode::k_Insert) {
        m_Insert.Finish();
    }

    if (m_Mode == EditMode::k_Replace) {
        m_Replace.Finish();
    }

    if (IsVisual()) {
        m_LastVisuals[GetDocument().GetId()] = {m_VisualAnchor, GetDocument().GetCursor(), m_Mode == EditMode::k_VisualLine};
    }

    m_Status.ClearMessage();
    m_Mode = EditMode::k_Normal;
    GetDocument().StopTyping();

    NotifyObservers();
}

void Editor::EnterVisual(bool linewise)
{
    if (!IsVisual()) {
        m_VisualAnchor = GetDocument().GetCursor();
    }

    m_Status.ClearMessage();
    m_Mode = linewise ? EditMode::k_VisualLine : EditMode::k_Visual;

    NotifyObservers();
}

void Editor::SwapVisualEnds()
{
    Position cursor = GetDocument().GetCursor();
    GetDocument().MoveCursor(m_VisualAnchor, m_VisualAnchor.col);
    m_VisualAnchor = cursor;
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
    m_Mode = it->second.linewise ? EditMode::k_VisualLine : EditMode::k_Visual;
    GetDocument().MoveCursor(cursor, cursor.col);

    NotifyObservers();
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
