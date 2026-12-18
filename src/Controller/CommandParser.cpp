#include "Controller/CommandParser.h"
#include "Model/Utf8.h"

#include <algorithm>
#include <utility>

namespace Nib {

CommandParser::CommandParser(KeyStream &keys, Viewport &viewport):
    m_Keys{keys},
    m_Viewport{viewport}
{
}

std::unique_ptr<Command> CommandParser::FeedKey(Key key)
{
    if (IsIdle()) {
        m_KeyCount = 0;
        m_CommandKeys.clear();
        m_HasCount = false;
    }

    ++m_KeyCount;
    if (m_CharKey != Keys::k_None) {
        m_CommandKeys.push_back(key);
        return FeedCharKey(key);
    }

    if (Keys::IsDigit(key) && (key != '0' || m_Count > 0)) {
        m_Count = AddDigit(m_Count, key);
        m_HasCount = true;
        return nullptr;
    }

    m_CommandKeys.push_back(key);
    if (!m_Operator) {
        return FeedFirstKey(key);
    }

    return FeedMotionKey(key);
}

size_t CommandParser::GetCount() const
{
    return m_LastCount;
}

size_t CommandParser::GetKeyCount() const
{
    return m_KeyCount;
}

const std::vector<Key> &CommandParser::GetCommandKeys() const
{
    return m_CommandKeys;
}

bool CommandParser::IsWaitingForChar() const
{
    return m_CharKey != Keys::k_None;
}

void CommandParser::Reset()
{
    m_Count = 0;
    m_HasCount = false;
    m_Operator.reset();
    m_CharKey = Keys::k_None;
}

size_t CommandParser::AddDigit(size_t number, Key digit)
{
    return std::min(number * 10 + static_cast<size_t>(digit - '0'), k_MaxCount);
}

std::unique_ptr<Command> CommandParser::FeedFirstKey(Key key)
{
    bool hasCount = m_Count > 0;
    size_t count = TakeCount();
    m_Operator = MakeOperator(key);
    if (m_Operator) {
        m_OperatorKey = key;
        m_OperatorCount = count;
        return nullptr;
    }

    m_LastCount = count;
    if (IsMotionPrefix(key)) {
        m_CharKey = key;
        return nullptr;
    }

    switch (key) {
    case 'i':
        return std::make_unique<InsertCommand>(InsertPlace::k_BeforeCursor);

    case 'a':
        return std::make_unique<InsertCommand>(InsertPlace::k_AfterCursor);

    case 'I':
        return std::make_unique<InsertCommand>(InsertPlace::k_LineStart);

    case 'A':
        return std::make_unique<InsertCommand>(InsertPlace::k_LineEnd);

    case 'o':
        return std::make_unique<InsertCommand>(InsertPlace::k_LineBelow);

    case 'O':
        return std::make_unique<InsertCommand>(InsertPlace::k_LineAbove);

    case 'x':
        return std::make_unique<OperatorCommand>(MakeOperator('d'), std::make_unique<RightMotion>());

    case 'X':
        return std::make_unique<OperatorCommand>(MakeOperator('d'), std::make_unique<LeftMotion>());

    case 's':
        return std::make_unique<OperatorCommand>(MakeOperator('c'), std::make_unique<RightMotion>());

    case 'S':
        return std::make_unique<OperatorCommand>(MakeOperator('c'), std::make_unique<CurrentLineMotion>());

    case 'D':
        return std::make_unique<OperatorCommand>(MakeOperator('d'), std::make_unique<LineEndMotion>());

    case 'C':
        return std::make_unique<OperatorCommand>(MakeOperator('c'), std::make_unique<LineEndMotion>());

    case 'Y':
        return std::make_unique<OperatorCommand>(MakeOperator('y'), std::make_unique<LineEndMotion>());

    case 'r':
        m_CharKey = key;
        return nullptr;

    case 'R':
        return std::make_unique<ReplaceModeCommand>();

    case 'v':
        return std::make_unique<VisualCommand>(false);

    case 'V':
        return std::make_unique<VisualCommand>(true);

    case 'J':
        return std::make_unique<JoinCommand>();

    case 'q':
        if (m_Keys.IsRecording()) {
            return std::make_unique<StopRecordingCommand>(m_Keys);
        }

        m_CharKey = key;
        return nullptr;

    case '@':
        m_CharKey = key;
        return nullptr;

    case 'p':
        return std::make_unique<PasteCommand>(PastePlace::k_AfterCursor);

    case 'P':
        return std::make_unique<PasteCommand>(PastePlace::k_BeforeCursor);

    case 'u':
        return std::make_unique<UndoCommand>();

    case Keys::k_CtrlR:
        return std::make_unique<RedoCommand>();

    case '.':
        return std::make_unique<RepeatCommand>(m_Keys, hasCount);

    case Keys::k_CtrlG:
        return std::make_unique<FileInfoCommand>();

    case Keys::k_CtrlN:
        return std::make_unique<SwitchFileCommand>(FileDirection::k_Next);

    case Keys::k_CtrlP:
        return std::make_unique<SwitchFileCommand>(FileDirection::k_Previous);

    case Keys::k_CtrlW:
        return std::make_unique<CloseFileCommand>();

    case Keys::k_CtrlS:
        return std::make_unique<SplitViewCommand>();

    case Keys::k_CtrlF:
        return std::make_unique<PageCommand>(m_Viewport, ScrollDirection::k_Down);

    case Keys::k_CtrlB:
        return std::make_unique<PageCommand>(m_Viewport, ScrollDirection::k_Up);

    case Keys::k_CtrlD:
        return std::make_unique<HalfPageCommand>(m_Viewport, ScrollDirection::k_Down, hasCount);

    case Keys::k_CtrlU:
        return std::make_unique<HalfPageCommand>(m_Viewport, ScrollDirection::k_Up, hasCount);

    case 'n':
        return std::make_unique<SearchCommand>(SearchDirection::k_Same);

    case 'N':
        return std::make_unique<SearchCommand>(SearchDirection::k_Opposite);

    case ':':
    case '/':
    case '?':
        return std::make_unique<CommandLineCommand>(static_cast<char>(key));

    default:
        break;
    }

    std::unique_ptr<Motion> motion = MakeMotion(key);
    if (motion) {
        return std::make_unique<MotionCommand>(std::move(motion));
    }

    return nullptr;
}

std::unique_ptr<Command> CommandParser::FeedMotionKey(Key key)
{
    size_t count = TakeCount();
    m_LastCount = std::min(m_OperatorCount * count, k_MaxCount);
    if (IsMotionPrefix(key)) {
        m_CharKey = key;
        return nullptr;
    }

    std::unique_ptr<Operator> op = std::move(m_Operator);
    std::unique_ptr<Motion> motion;
    if (key == m_OperatorKey) {
        motion = std::make_unique<CurrentLineMotion>();
    } else if (m_OperatorKey == 'c' && (key == 'w' || key == 'W')) {
        motion = std::make_unique<ChangeWordMotion>(key == 'W');
    } else {
        motion = MakeMotion(key);
    }

    if (!motion) {
        return nullptr;
    }

    return std::make_unique<OperatorCommand>(std::move(op), std::move(motion));
}

std::unique_ptr<Command> CommandParser::FeedCharKey(Key key)
{
    Key charKey = m_CharKey;
    m_CharKey = Keys::k_None;
    std::unique_ptr<Operator> op = std::move(m_Operator);
    if (key == Keys::k_Escape || key < 0 || key > 0x10FFFF) {
        return nullptr;
    }

    switch (charKey) {
    case 'r':
        return std::make_unique<ReplaceCommand>(Utf8::EncodeChar(static_cast<char32_t>(key)));

    case 'q':
        return std::make_unique<RecordCommand>(m_Keys, key);

    case '@':
        return std::make_unique<MacroCommand>(m_Keys, key);

    default:
        break;
    }

    if (charKey == 'g' && key == 'v' && !op) {
        return std::make_unique<ReselectCommand>();
    }

    std::unique_ptr<Motion> motion;
    if (charKey == 'g') {
        if (key != 'g') {
            return nullptr;
        }

        motion = std::make_unique<GoToLineMotion>();
    } else {
        m_LastFindKey = charKey;
        m_LastFindChar = Utf8::EncodeChar(static_cast<char32_t>(key));
        motion = MakeFindMotion(charKey, m_LastFindChar, false);
    }

    if (op) {
        return std::make_unique<OperatorCommand>(std::move(op), std::move(motion));
    }

    return std::make_unique<MotionCommand>(std::move(motion));
}

size_t CommandParser::TakeCount()
{
    size_t count = m_Count == 0 ? 1 : m_Count;
    m_Count = 0;

    return count;
}

std::unique_ptr<Motion> CommandParser::MakeMotion(Key key) const
{
    switch (key) {
    case 'h':
        return std::make_unique<LeftMotion>();

    case 'l':
        return std::make_unique<RightMotion>();

    case 'j':
        return std::make_unique<DownMotion>();

    case 'k':
        return std::make_unique<UpMotion>();

    case 'w':
    case 'W':
        return std::make_unique<WordForwardMotion>(key == 'W');

    case 'b':
    case 'B':
        return std::make_unique<WordBackwardMotion>(key == 'B');

    case 'e':
    case 'E':
        return std::make_unique<WordEndMotion>(key == 'E');

    case '0':
        return std::make_unique<LineStartMotion>();

    case '^':
        return std::make_unique<FirstNonBlankMotion>();

    case '$':
        return std::make_unique<LineEndMotion>();

    case '%':
        return std::make_unique<MatchBracketMotion>();

    case 'G':
        return std::make_unique<GoToLineMotion>(!m_HasCount);

    case 'n':
        return std::make_unique<SearchMotion>(SearchDirection::k_Same);

    case 'N':
        return std::make_unique<SearchMotion>(SearchDirection::k_Opposite);

    case ';':
        if (m_LastFindKey == Keys::k_None) {
            return nullptr;
        }

        return MakeFindMotion(m_LastFindKey, m_LastFindChar, true);

    default:
        return nullptr;
    }
}

bool CommandParser::IsIdle() const
{
    return m_Count == 0 && !m_Operator && m_CharKey == Keys::k_None;
}

bool CommandParser::IsMotionPrefix(Key key)
{
    switch (key) {
    case 'f':
    case 'F':
    case 't':
    case 'T':
    case 'g':
        return true;

    default:
        return false;
    }
}

std::unique_ptr<Operator> CommandParser::MakeOperator(Key key)
{
    switch (key) {
    case 'd':
        return std::make_unique<DeleteOperator>();

    case 'c':
        return std::make_unique<ChangeOperator>();

    case 'y':
        return std::make_unique<YankOperator>();

    default:
        return nullptr;
    }
}

std::unique_ptr<Motion> CommandParser::MakeFindMotion(Key findKey, const std::string &c, bool repeat)
{
    bool till = findKey == 't' || findKey == 'T';
    if (findKey == 'F' || findKey == 'T') {
        return std::make_unique<FindCharBackwardMotion>(c, till, repeat);
    }

    return std::make_unique<FindCharForwardMotion>(c, till, repeat);
}

} // namespace Nib
