#include "Controller/Mode.h"
#include "Controller/Command.h"
#include "Controller/Motion.h"
#include "Model/Document.h"
#include "Model/StatusLine.h"
#include "Model/Utf8.h"

#include <algorithm>
#include <filesystem>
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
    if (key != Keys::k_CtrlW) {
        editor.CancelClose();
    }

    if (editor.IsPicking() && key != Keys::k_CtrlS) {
        if (Keys::IsDigit(key)) {
            editor.MergeWithTab(static_cast<size_t>(key - '0'));
            return;
        }

        editor.CancelPicking();
    }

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
        editor.GetInsertSession().BreakLine();
        break;

    case Keys::k_Backspace:
        editor.GetInsertSession().EraseBackward();
        break;

    default:
        if (Keys::IsPrintable(key) || key == '\t') {
            editor.GetInsertSession().Type(Utf8::EncodeChar(static_cast<char32_t>(key)));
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
        editor.GetReplaceSession().Type("\n");
        break;

    case Keys::k_Backspace:
        editor.GetReplaceSession().EraseBackward();
        break;

    default:
        if (Keys::IsPrintable(key) || key == '\t') {
            editor.GetReplaceSession().Type(Utf8::EncodeChar(static_cast<char32_t>(key)));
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
            editor.GetCommandLine().Type(Utf8::EncodeChar(static_cast<char32_t>(key)));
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
            Quit(editor, false);
        }
    } else if (name == "e") {
        if (!Edit(editor, arg)) {
            editor.ReportFailure();
        }
    } else if (name == "noh" || name == "nohlsearch") {
        editor.GetLastSearch().HideHighlight();
        editor.NotifyObservers();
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
    std::filesystem::path target = name.empty() ? document.GetFilename() : std::filesystem::path{name};
    if (target.empty()) {
        status.ShowMessage("No file name");
        return false;
    }

    if (!document.Save(target)) {
        if (!Document::IsFileReadable(target)) {
            status.ShowMessage("Do not have permission to open the file");
        } else if (document.IsReadOnly() && document.IsSameFile(target)) {
            status.ShowMessage("\"" + target.string() + "\" is read-only (use :w <name> to save a copy)");
        } else {
            status.ShowMessage("Can't open \"" + target.string() + "\" for writing");
        }

        return false;
    }

    status.ShowMessage("\"" + target.string() + "\" written");

    return true;
}

bool CommandLineMode::Edit(Editor &editor, const std::string &name)
{
    if (name.empty()) {
        editor.GetStatusLine().ShowMessage("No file name");
        return false;
    }

    return editor.OpenDocument(name);
}

void CommandLineMode::Quit(Editor &editor, bool force)
{
    const Document *unsaved = editor.FindUnsavedDocument();
    if (!force && unsaved) {
        std::string message = "No write since last change";
        if (unsaved != &editor.GetDocument()) {
            const std::filesystem::path &filename = unsaved->GetFilename();
            message += " for " + (filename.empty() ? std::string{"[No Name]"} : "\"" + filename.string() + "\"");
        }

        editor.GetStatusLine().ShowMessage(message + " (add ! to override)");
        return;
    }

    editor.Quit();
}

bool CommandLineMode::ReadFile(Editor &editor, const std::string &path)
{
    Document &document = editor.GetDocument();
    StatusLine &status = editor.GetStatusLine();
    std::filesystem::path target = path.empty() ? document.GetFilename() : std::filesystem::path{path};
    if (target.empty()) {
        status.ShowMessage("No file name");
        return false;
    }

    if (!document.InsertFile(target)) {
        status.ShowMessage("Can't open file " + target.string());
        return false;
    }

    status.ShowMessage("\"" + target.string() + "\"");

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
