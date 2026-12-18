#include "Controller/Mode.h"
#include "Controller/Command.h"
#include "Controller/Motion.h"
#include "Model/Document.h"
#include "Model/StatusLine.h"

#include <algorithm>
#include <memory>

namespace Nib {

void Mode::HandleKey(Editor &editor, Key key)
{
    DoHandleKey(editor, key);
}

NormalMode::NormalMode(KeyStream &keys, Viewport &viewport):
    m_Keys{keys},
    m_Parser{keys, viewport}
{
}

void NormalMode::DoHandleKey(Editor &editor, Key key)
{
    std::unique_ptr<Command> command = m_Parser.FeedKey(key);
    if (!command) {
        return;
    }

    if (!command->IsRecordable()) {
        m_Keys.Unrecord(m_Parser.GetKeyCount());
    }

    command->Execute(editor, m_Parser.GetCount());
    if (command->IsRepeatable() && !editor.HasFailed()) {
        m_Keys.StartChange(m_Parser.GetCommandKeys(), m_Parser.GetCount());
    }
}

void InsertMode::DoHandleKey(Editor &editor, Key key)
{
    switch (key) {
    case Keys::k_Escape:
        editor.EnterNormal();
        break;

    case Keys::k_Enter:
        editor.GetInsertSession().Type('\n');
        break;

    case Keys::k_Backspace:
        editor.GetInsertSession().EraseBackward();
        break;

    default:
        if (Keys::IsPrintable(key) || key == '\t') {
            editor.GetInsertSession().Type(static_cast<char>(key));
        }
        break;
    }
}

void ReplaceMode::DoHandleKey(Editor &editor, Key key)
{
    switch (key) {
    case Keys::k_Escape:
        editor.EnterNormal();
        break;

    case Keys::k_Enter:
        editor.GetReplaceSession().Type('\n');
        break;

    case Keys::k_Backspace:
        editor.GetReplaceSession().EraseBackward();
        break;

    default:
        if (Keys::IsPrintable(key) || key == '\t') {
            editor.GetReplaceSession().Type(static_cast<char>(key));
        }
        break;
    }
}

void CommandLineMode::DoHandleKey(Editor &editor, Key key)
{
    switch (key) {
    case Keys::k_Escape:
        editor.LeaveCommandLine();
        break;

    case Keys::k_Backspace:
        if (editor.GetCommandLine().HasTyped()) {
            editor.GetCommandLine().Erase();
        } else {
            editor.LeaveCommandLine();
        }
        break;

    case Keys::k_Enter:
        Submit(editor);
        break;

    default:
        if (Keys::IsPrintable(key)) {
            editor.GetCommandLine().Type(static_cast<char>(key));
        }
        break;
    }
}

void CommandLineMode::Submit(Editor &editor)
{
    char prefix = editor.GetCommandLine().GetText().front();
    std::string typed = editor.LeaveCommandLine();
    if (prefix == ':') {
        Execute(editor, Trim(typed));
        return;
    }

    Search(editor, typed, prefix == '/');
}

void CommandLineMode::Execute(Editor &editor, const std::string &command)
{
    if (command.empty()) {
        return;
    }

    size_t split = command.find_first_of(" \t");
    std::string name = command.substr(0, split);
    std::string arg = split == std::string::npos ? "" : Trim(command.substr(split));

    if (IsAllDigits(name)) {
        GoToLineMotion{}.MoveCursor(editor, ParseLineNumber(name));
    } else if (name == "$") {
        GoToLineMotion{}.MoveCursor(editor, editor.GetDocument().GetBuffer().GetLineCount());
    } else if (name == "w") {
        Write(editor, arg);
    } else if (name == "q") {
        Quit(editor, false);
    } else if (name == "q!") {
        Quit(editor, true);
    } else if (name == "wq") {
        if (Write(editor, arg)) {
            Quit(editor, true);
        }
    } else if (name == "r") {
        if (ReadFile(editor, arg)) {
            FirstNonBlankMotion{}.MoveCursor(editor, 1);
        }
    } else {
        editor.GetStatusLine().ShowMessage("Not an editor command: " + command);
        editor.ReportFailure();
    }
}

void CommandLineMode::Search(Editor &editor, const std::string &pattern, bool forward)
{
    editor.GetLastSearch().Set(pattern.empty() ? editor.GetLastSearch().GetPattern() : pattern, forward);
    SearchCommand{SearchDirection::k_Same}.Execute(editor, 1);
}

bool CommandLineMode::Write(Editor &editor, const std::string &name)
{
    Document &document = editor.GetDocument();
    StatusLine &status = editor.GetStatusLine();
    std::string target = name.empty() ? document.GetFilename() : name;
    if (target.empty()) {
        status.ShowMessage("No file name");
        return false;
    }

    if (!document.Save(target)) {
        status.ShowMessage("Can't open \"" + target + "\" for writing");
        return false;
    }

    status.ShowMessage("\"" + target + "\" written");

    return true;
}

void CommandLineMode::Quit(Editor &editor, bool force)
{
    if (!force && editor.GetDocument().GetBuffer().IsModified()) {
        editor.GetStatusLine().ShowMessage("No write since last change (add ! to override)");
        return;
    }

    editor.Quit();
}

bool CommandLineMode::ReadFile(Editor &editor, const std::string &path)
{
    Document &document = editor.GetDocument();
    StatusLine &status = editor.GetStatusLine();
    std::string target = path.empty() ? document.GetFilename() : path;
    if (target.empty()) {
        status.ShowMessage("No file name");
        return false;
    }

    if (!document.InsertFile(target)) {
        status.ShowMessage("Can't open file " + target);
        return false;
    }

    status.ShowMessage("\"" + target + "\"");

    return true;
}

std::string CommandLineMode::Trim(const std::string &s)
{
    size_t first = s.find_first_not_of(" \t");
    if (first == std::string::npos) {
        return "";
    }

    size_t last = s.find_last_not_of(" \t");

    return s.substr(first, last - first + 1);
}

bool CommandLineMode::IsAllDigits(const std::string &s)
{
    return !s.empty() && std::all_of(s.begin(), s.end(), [](char c) { return Keys::IsDigit(c); });
}

size_t CommandLineMode::ParseLineNumber(const std::string &s)
{
    size_t n = 0;
    for (char c : s) {
        n = CommandParser::AddDigit(n, c);
    }

    return n;
}

} // namespace Nib
