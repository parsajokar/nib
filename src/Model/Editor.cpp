#include "Model/Editor.h"
#include "Model/Buffer.h"
#include "Model/Position.h"

#include <utility>

namespace Nib {

Editor::Editor(std::string filename):
    m_Document{*this, std::move(filename)},
    m_Insert{m_Document},
    m_Replace{m_Document},
    m_CommandLine{*this},
    m_Status{*this}
{
    const std::string &name = m_Document.GetFilename();
    if (!name.empty()) {
        m_Status.ShowMessage("\"" + name + "\"");
    }
}

Document &Editor::GetDocument()
{
    return m_Document;
}

const Document &Editor::GetDocument() const
{
    return m_Document;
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

bool Editor::IsQuitting() const
{
    return m_Quit;
}

void Editor::EnterInsert(size_t count)
{
    StartInsert(count, false);
}

void Editor::OpenLineBelow(size_t count)
{
    StartInsert(count, true);

    size_t row = m_Document.GetCursor().row;
    Position end = m_Document.InsertText(m_Document.GetBuffer().GetLineEnd(row), "\n");
    m_Document.MoveCursor(end, 0);
}

void Editor::OpenLineAbove(size_t count)
{
    StartInsert(count, true);

    size_t row = m_Document.GetCursor().row;
    m_Document.InsertText({row, 0}, "\n");
    m_Document.MoveCursor({row, 0}, 0);
}

void Editor::EnterReplace(size_t count)
{
    m_Status.ClearMessage();
    m_Mode = EditMode::k_Replace;
    m_Replace.Start(count);
    m_Document.StartTyping();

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

    m_Status.ClearMessage();
    m_Mode = EditMode::k_Normal;
    m_Document.StopTyping();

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
    m_Insert.Start(count, opensLine);
    m_Document.StartTyping();

    NotifyObservers();
}

} // namespace Nib
