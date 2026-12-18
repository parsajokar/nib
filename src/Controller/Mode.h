#ifndef MODE_H
#define MODE_H

#include "Controller/CommandParser.h"
#include "Controller/KeyStream.h"
#include "Controller/Operators.h"
#include "Model/Editor.h"
#include "Model/Keys.h"
#include "Model/Region.h"
#include "View/Viewport.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Nib {

class Mode {
public:
    void HandleKey(Editor &editor, Key key);

    virtual ~Mode() = default;

private:
    virtual void DoHandleKey(Editor &editor, Key key) = 0;
};

class NormalMode : public Mode {
public:
    NormalMode(KeyStream &keys, CommandParser &parser);

private:
    void DoHandleKey(Editor &editor, Key key) override;

    KeyStream &m_Keys;
    CommandParser &m_Parser;
};

class VisualMode : public Mode {
public:
    VisualMode(KeyStream &keys, CommandParser &parser);

private:
    void DoHandleKey(Editor &editor, Key key) override;
    bool HandleSelectionKey(Editor &editor, Key key);
    void ApplyOperator(Editor &editor, Operator &op, const Region &region, const std::vector<Key> &keys);

    static void ToggleVisual(Editor &editor, EditMode mode);
    static std::unique_ptr<Operator> MakeOperator(Key key, bool block);
    static Region AdjustRegion(Key key, const Region &region);
    static std::vector<Key> MakeRepeatKeys(const Editor &editor);
    static void AppendMove(std::vector<Key> &keys, size_t count, Key key);

    KeyStream &m_Keys;
    CommandParser &m_Parser;
    bool m_ReplacePending = false;
};

class InsertMode : public Mode {
private:
    void DoHandleKey(Editor &editor, Key key) override;
};

class ReplaceMode : public Mode {
private:
    void DoHandleKey(Editor &editor, Key key) override;
};

class CommandLineMode : public Mode {
private:
    void DoHandleKey(Editor &editor, Key key) override;
    void Submit(Editor &editor);
    void Execute(Editor &editor, std::string_view command);
    void Search(Editor &editor, const std::string &pattern, bool forward);

    static bool Write(Editor &editor, std::string_view name);
    static bool Edit(Editor &editor, std::string_view name);
    static void Quit(Editor &editor, bool force);
    static bool ReadFile(Editor &editor, std::string_view path);

    static std::string_view Trim(std::string_view s);
    static std::optional<size_t> ParseLineNumber(std::string_view s);
};

} // namespace Nib

#endif
