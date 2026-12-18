#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include "Controller/Command.h"
#include "Controller/KeyStream.h"
#include "Controller/Motion.h"
#include "Controller/Operators.h"
#include "Model/Keys.h"
#include "View/Viewport.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace Nib {

class CommandParser {
public:
    CommandParser(KeyStream &keys, Viewport &viewport);

    std::unique_ptr<Command> FeedKey(Key key);
    size_t GetCount() const;
    size_t GetKeyCount() const;
    const std::vector<Key> &GetCommandKeys() const;
    bool IsWaitingForChar() const;
    void Reset();

    static size_t AddDigit(size_t number, Key digit);

private:
    static constexpr size_t k_MaxCount = 999999999;

    std::unique_ptr<Command> FeedFirstKey(Key key);
    std::unique_ptr<Command> FeedMotionKey(Key key);
    std::unique_ptr<Command> FeedCharKey(Key key);
    size_t TakeCount();
    bool IsIdle() const;
    std::unique_ptr<Motion> MakeMotion(Key key) const;

    static bool IsMotionPrefix(Key key);
    static std::unique_ptr<Operator> MakeOperator(Key key);
    static std::unique_ptr<Motion> MakeFindMotion(Key findKey, const std::string &c, bool repeat);

    KeyStream &m_Keys;
    Viewport &m_Viewport;
    size_t m_KeyCount = 0;
    std::vector<Key> m_CommandKeys;
    size_t m_Count = 0;
    bool m_HasCount = false;
    size_t m_LastCount = 1;
    std::unique_ptr<Operator> m_Operator;
    Key m_OperatorKey = Keys::k_None;
    size_t m_OperatorCount = 1;
    Key m_CharKey = Keys::k_None;
    Key m_LastFindKey = Keys::k_None;
    std::string m_LastFindChar;
};

} // namespace Nib

#endif
