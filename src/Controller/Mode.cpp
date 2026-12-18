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
            char32_t replacement = static_cast<char32_t>(key);
            auto replace = [replacement](char32_t) {
                return replacement;
            };
            MapOperator op{replace};
            ApplyOperator(editor, op, editor.GetRegion(), {'r', key});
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
    bool block = editor.GetMode() == EditMode::k_VisualBlock;
    switch (key) {
    case Keys::k_Escape:
        editor.EnterNormal();
        return true;

    case 'v':
        ToggleVisual(editor, EditMode::k_Visual);
        return true;

    case 'V':
        ToggleVisual(editor, EditMode::k_VisualLine);
        return true;

    case Keys::k_CtrlV:
        ToggleVisual(editor, EditMode::k_VisualBlock);
        return true;

    case 'o':
        editor.SwapVisualEnds();
        return true;

    case 'O':
        if (block) {
            editor.SwapBlockSides();
        } else {
            editor.SwapVisualEnds();
        }

        return true;

    case 'r':
        m_ReplacePending = true;
        return true;

    default:
        break;
    }

    std::unique_ptr<Operator> op = MakeOperator(key, block);
    if (!op) {
        return false;
    }

    ApplyOperator(editor, *op, AdjustRegion(key, editor.GetRegion()), {key});

    return true;
}

void VisualMode::ApplyOperator(Editor &editor, Operator &op, const Region &region, const std::vector<Key> &keys)
{
    std::vector<Key> repeat = MakeRepeatKeys(editor);
    repeat.insert(repeat.end(), keys.begin(), keys.end());
    editor.EnterNormal();

    op.Apply(editor, region);
    if (op.IsRepeatable() && !editor.HasFailed()) {
        m_Keys.StartChange(repeat, 1);
    }
}

void VisualMode::ToggleVisual(Editor &editor, EditMode mode)
{
    if (editor.GetMode() == mode) {
        editor.EnterNormal();
    } else {
        editor.EnterVisual(mode);
    }
}

std::unique_ptr<Operator> VisualMode::MakeOperator(Key key, bool block)
{
    switch (key) {
    case 'd':
    case 'x':
    case 'D':
    case 'X':
        return std::make_unique<DeleteOperator>();

    case 'y':
    case 'Y':
        return std::make_unique<YankOperator>();

    case 'c':
    case 's':
    case 'C':
    case 'S':
    case 'R':
        return std::make_unique<ChangeOperator>();

    case 'J':
        return std::make_unique<JoinOperator>();

    case '~':
        return std::make_unique<MapOperator>(MapOperator::ToggleCase);

    case 'u':
        return std::make_unique<MapOperator>(MapOperator::MakeLower);

    case 'U':
        return std::make_unique<MapOperator>(MapOperator::MakeUpper);

    case 'p':
        return std::make_unique<PutOperator>(false);

    case 'P':
        return std::make_unique<PutOperator>(true);

    case 'I':
    case 'A':
        if (!block) {
            return nullptr;
        }

        return std::make_unique<BlockInsertOperator>(key == 'A');

    default:
        return nullptr;
    }
}

Region VisualMode::AdjustRegion(Key key, const Region &region)
{
    switch (key) {
    case 'D':
    case 'C':
        return region.ExtendToLineEnd();

    case 'X':
    case 'Y':
    case 'S':
    case 'R':
        return region.ExpandToLines();

    default:
        return region;
    }
}

std::vector<Key> VisualMode::MakeRepeatKeys(const Editor &editor)
{
    Region region = editor.GetRegion();
    size_t lastRow = region.GetLastRow();
    size_t lines = lastRow - region.from.row + 1;
    std::vector<Key> keys;
    switch (region.kind) {
    case RegionKind::k_Linewise:
        keys.push_back('V');
        AppendMove(keys, lines - 1, 'j');
        return keys;

    case RegionKind::k_Block:
        keys.push_back(Keys::k_CtrlV);
        AppendMove(keys, lines - 1, 'j');
        if (region.toLineEnd) {
            keys.push_back('$');
        } else {
            AppendMove(keys, region.right - region.left - 1, 'l');
        }

        return keys;

    case RegionKind::k_Charwise:
        break;
    }

    keys.push_back('v');
    if (lines > 1) {
        AppendMove(keys, lines - 1, 'j');
        keys.push_back('0');
    }

    const std::string &last = editor.GetDocument().GetBuffer().GetLine(lastRow);
    size_t start = lines == 1 ? region.from.col : 0;
    size_t end = region.to.row == lastRow ? region.to.col : last.size();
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

void CommandLineMode::Execute(Editor &editor, std::string_view command)
{
    if (command.empty()) {
        return;
    }

    size_t split = command.find_first_of(" \t");
    std::string_view name = command.substr(0, split);
    std::string_view arg = split == std::string_view::npos ? "" : Trim(command.substr(split));

    std::optional<size_t> line = ParseLineNumber(name);
    if (line) {
        GoToLineMotion{}.MoveCursor(editor, *line);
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
        editor.GetStatusLine().ShowMessage("Not an editor command: " + std::string{command});
        editor.ReportFailure();
    }
}

void CommandLineMode::Search(Editor &editor, const std::string &pattern, bool forward)
{
    editor.GetLastSearch().Set(pattern.empty() ? editor.GetLastSearch().GetPattern() : pattern, forward);
    SearchCommand{SearchDirection::k_Same}.Execute(editor, 1);
}

bool CommandLineMode::Write(Editor &editor, std::string_view name)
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

bool CommandLineMode::Edit(Editor &editor, std::string_view name)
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

bool CommandLineMode::ReadFile(Editor &editor, std::string_view path)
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

std::string_view CommandLineMode::Trim(std::string_view s)
{
    size_t first = s.find_first_not_of(" \t");
    if (first == std::string_view::npos) {
        return "";
    }

    size_t last = s.find_last_not_of(" \t");

    return s.substr(first, last - first + 1);
}

std::optional<size_t> CommandLineMode::ParseLineNumber(std::string_view s)
{
    if (s.empty()) {
        return std::nullopt;
    }

    size_t n = 0;
    for (char c : s) {
        if (!Keys::IsDigit(c)) {
            return std::nullopt;
        }

        n = CommandParser::AddDigit(n, c);
    }

    return n;
}

} // namespace Nib
