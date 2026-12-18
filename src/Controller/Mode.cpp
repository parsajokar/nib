#include "Controller/Mode.h"
#include "Controller/Command.h"
#include "Controller/Motion.h"
#include "Model/Document.h"
#include "Model/Registers.h"
#include "Model/StatusLine.h"
#include "Model/Utf8.h"

#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <memory>

namespace Nib {

void Mode::HandleKey(Editor &editor, Key key)
{
    DoHandleKey(editor, key);
}

NormalMode::NormalMode(KeyStream &keys, CommandParser &parser):
    m_Keys{keys},
    m_Parser{parser}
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

VisualMode::VisualMode(KeyStream &keys, CommandParser &parser):
    m_Keys{keys},
    m_Parser{parser}
{
}

void VisualMode::DoHandleKey(Editor &editor, Key key)
{
    if (m_ReplacePending) {
        m_ReplacePending = false;
        if (Keys::IsPrintable(key)) {
            ReplaceSelection(editor, key);
        }

        return;
    }

    if (!m_Parser.IsWaitingForChar() && HandleSelectionKey(editor, key)) {
        m_Parser.Reset();
        return;
    }

    std::unique_ptr<Command> command = m_Parser.FeedKey(key);
    if (command && command->IsMovement()) {
        command->Execute(editor, m_Parser.GetCount());
    }
}

bool VisualMode::HandleSelectionKey(Editor &editor, Key key)
{
    bool linewise = editor.GetMode() == EditMode::k_VisualLine;
    switch (key) {
    case Keys::k_Escape:
        editor.EnterNormal();
        return true;

    case 'v':
        if (linewise) {
            editor.EnterVisual(false);
        } else {
            editor.EnterNormal();
        }

        return true;

    case 'V':
        if (linewise) {
            editor.EnterNormal();
        } else {
            editor.EnterVisual(true);
        }

        return true;

    case 'o':
        editor.SwapVisualEnds();
        return true;

    case 'y':
        ApplyOperator(editor, std::make_unique<YankOperator>(), false);
        return true;

    case 'Y':
        ApplyOperator(editor, std::make_unique<YankOperator>(), true);
        return true;

    case 'r':
        m_ReplacePending = true;
        return true;

    default:
        break;
    }

    std::vector<Key> keys = MakeRepeatKeys(editor);
    if (!ApplyEdit(editor, key)) {
        return false;
    }

    if (!editor.HasFailed()) {
        keys.push_back(key);
        m_Keys.StartChange(keys, 1);
    }

    return true;
}

void VisualMode::ReplaceSelection(Editor &editor, Key key)
{
    std::vector<Key> keys = MakeRepeatKeys(editor);
    char32_t replacement = static_cast<char32_t>(key);
    auto replace = [replacement](char32_t) {
        return replacement;
    };
    MapSelection(editor, replace);

    keys.push_back('r');
    keys.push_back(key);
    m_Keys.StartChange(keys, 1);
}

bool VisualMode::ApplyEdit(Editor &editor, Key key)
{
    switch (key) {
    case 'd':
    case 'x':
        ApplyOperator(editor, std::make_unique<DeleteOperator>(), false);
        return true;

    case 'D':
    case 'X':
        ApplyOperator(editor, std::make_unique<DeleteOperator>(), true);
        return true;

    case 'c':
    case 's':
        ApplyOperator(editor, std::make_unique<ChangeOperator>(), false);
        return true;

    case 'C':
    case 'S':
    case 'R':
        ApplyOperator(editor, std::make_unique<ChangeOperator>(), true);
        return true;

    case 'J':
        JoinSelection(editor);
        return true;

    case '~':
        MapSelection(editor, ToggleCase);
        return true;

    case 'u':
        MapSelection(editor, MakeLower);
        return true;

    case 'U':
        MapSelection(editor, MakeUpper);
        return true;

    case 'p':
        PutOverSelection(editor, false);
        return true;

    case 'P':
        PutOverSelection(editor, true);
        return true;

    default:
        return false;
    }
}

void VisualMode::ApplyOperator(Editor &editor, std::unique_ptr<Operator> op, bool linewise)
{
    Editor::Selection selection = editor.GetSelection();
    size_t lastRow = FindLastRow(selection);
    editor.EnterNormal();

    if (selection.linewise || linewise) {
        op->Apply(editor, {selection.from.row, 0}, {lastRow, 0}, true);
        return;
    }

    op->Apply(editor, selection.from, selection.to, false);
}

void VisualMode::JoinSelection(Editor &editor)
{
    Editor::Selection selection = editor.GetSelection();
    size_t lines = FindLastRow(selection) - selection.from.row + 1;
    editor.EnterNormal();

    editor.GetDocument().MoveCursor({selection.from.row, 0}, 0);
    JoinCommand{}.Execute(editor, lines);
}

void VisualMode::PutOverSelection(Editor &editor, bool keepRegister)
{
    Registers &registers = editor.GetRegisters();
    if (registers.GetText().empty()) {
        editor.GetStatusLine().ShowMessage("Nothing in register");
        editor.ReportFailure();
        return;
    }

    std::string text = registers.GetText();
    bool linewiseText = registers.IsLinewise();
    Editor::Selection selection = editor.GetSelection();
    Document &document = editor.GetDocument();
    Position from = selection.from;
    Position to = selection.linewise ? document.GetBuffer().GetLineEnd(FindLastRow(selection)) : selection.to;
    editor.EnterNormal();

    std::string erased = document.EraseText(from, to);
    if (!keepRegister) {
        registers.Store(selection.linewise ? erased + "\n" : erased, selection.linewise);
    }

    if (linewiseText && selection.linewise) {
        text.pop_back();
    } else if (linewiseText) {
        text.insert(0, "\n");
    }

    Position end = document.InsertText(from, text);
    if (linewiseText) {
        size_t row = selection.linewise ? from.row : from.row + 1;
        document.MoveCursor({row, 0}, 0);
        FirstNonBlankMotion{}.MoveCursor(editor, 1);
        return;
    }

    size_t col = Utf8::FindPrevChar(document.GetBuffer().GetLine(end.row), end.col);
    document.MoveCursor({end.row, col}, col);
}

void VisualMode::MapSelection(Editor &editor, const std::function<char32_t(char32_t)> &map)
{
    Editor::Selection selection = editor.GetSelection();
    Document &document = editor.GetDocument();
    Position from = selection.from;
    Position to = selection.linewise ? document.GetBuffer().GetLineEnd(FindLastRow(selection)) : selection.to;
    editor.EnterNormal();

    std::string text = document.GetBuffer().GetText(from, to);
    std::string mapped;
    for (size_t i = 0; i < text.size(); i = Utf8::FindNextChar(text, i)) {
        char32_t c = Utf8::DecodeChar(text, i);
        if (text[i] == '\n' || c == Utf8::k_Invalid) {
            mapped += text.substr(i, Utf8::FindNextChar(text, i) - i);
        } else {
            mapped += Utf8::EncodeChar(map(c));
        }
    }

    document.EraseText(from, to);
    document.InsertText(from, mapped);
    document.MoveCursor(from, from.col);
}

size_t VisualMode::FindLastRow(const Editor::Selection &selection)
{
    Position to = selection.to;

    return to.col == 0 && to.row > selection.from.row ? to.row - 1 : to.row;
}

std::vector<Key> VisualMode::MakeRepeatKeys(const Editor &editor)
{
    Editor::Selection selection = editor.GetSelection();
    size_t lastRow = FindLastRow(selection);
    size_t lines = lastRow - selection.from.row + 1;
    std::vector<Key> keys{selection.linewise ? 'V' : 'v'};
    if (selection.linewise) {
        AppendMove(keys, lines - 1, 'j');
        return keys;
    }

    const std::string &last = editor.GetDocument().GetBuffer().GetLine(lastRow);
    size_t end = selection.to.row == lastRow ? selection.to.col : last.size();
    size_t start = lines == 1 ? selection.from.col : 0;
    if (lines > 1) {
        AppendMove(keys, lines - 1, 'j');
        keys.push_back('0');
    }

    size_t chars = Utf8::CountChars(last, start, end);
    AppendMove(keys, chars > 0 ? chars - 1 : 0, 'l');

    return keys;
}

void VisualMode::AppendMove(std::vector<Key> &keys, size_t count, Key key)
{
    if (count == 0) {
        return;
    }

    for (char digit : std::to_string(count)) {
        keys.push_back(digit);
    }

    keys.push_back(key);
}

char32_t VisualMode::ToggleCase(char32_t c)
{
    wint_t w = static_cast<wint_t>(c);

    return static_cast<char32_t>(std::iswupper(w) ? std::towlower(w) : std::towupper(w));
}

char32_t VisualMode::MakeLower(char32_t c)
{
    return static_cast<char32_t>(std::towlower(static_cast<wint_t>(c)));
}

char32_t VisualMode::MakeUpper(char32_t c)
{
    return static_cast<char32_t>(std::towupper(static_cast<wint_t>(c)));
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
