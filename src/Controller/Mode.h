#ifndef MODE_H
#define MODE_H

#include "Controller/CommandParser.h"
#include "Controller/KeyStream.h"
#include "Controller/Operators.h"
#include "Model/Editor.h"
#include "Model/Keys.h"
#include "View/Viewport.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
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
    void ReplaceSelection(Editor &editor, Key key);

    static void ToggleVisual(Editor &editor, EditMode mode);
    static bool ApplyEdit(Editor &editor, Key key);
    static bool ApplyBlockEdit(Editor &editor, Key key);
    static void DeleteBlock(Editor &editor, bool toLineEnd, bool change);
    static std::string EraseBlock(Document &document, const Editor::Block &block);
    static void PutOverBlock(Editor &editor, bool keepRegister);
    static void SplitBlockTabs(Document &document, const Editor::Block &block, bool left, bool right);
    static void YankBlock(Editor &editor);
    static void InsertBlock(Editor &editor, bool append);
    static void MapBlock(Editor &editor, const std::function<char32_t(char32_t)> &map);
    static std::string MapText(const std::string &text, const std::function<char32_t(char32_t)> &map);
    static void ApplyOperator(Editor &editor, std::unique_ptr<Operator> op, bool linewise);
    static void JoinSelection(Editor &editor);
    static void PutOverSelection(Editor &editor, bool keepRegister);
    static void MapSelection(Editor &editor, const std::function<char32_t(char32_t)> &map);
    static size_t FindLastRow(const Editor::Selection &selection);
    static std::vector<Key> MakeRepeatKeys(const Editor &editor);
    static std::vector<Key> MakeBlockRepeatKeys(const Editor &editor);
    static void AppendMove(std::vector<Key> &keys, size_t count, Key key);
    static char32_t ToggleCase(char32_t c);
    static char32_t MakeLower(char32_t c);
    static char32_t MakeUpper(char32_t c);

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
    void Execute(Editor &editor, const std::string &command);
    void Search(Editor &editor, const std::string &pattern, bool forward);

    static bool Write(Editor &editor, const std::string &name);
    static bool Edit(Editor &editor, const std::string &name);
    static void Quit(Editor &editor, bool force);
    static bool ReadFile(Editor &editor, const std::string &path);

    static std::string Trim(const std::string &s);
    static bool IsAllDigits(const std::string &s);
    static size_t ParseLineNumber(const std::string &s);
};

} // namespace Nib

#endif
