#ifndef MODE_H
#define MODE_H

#include "Controller/CommandParser.h"
#include "Controller/KeyStream.h"
#include "Model/Editor.h"
#include "Model/Keys.h"
#include "View/Viewport.h"

#include <cstddef>
#include <string>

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
    NormalMode(KeyStream &keys, Viewport &viewport);

private:
    void DoHandleKey(Editor &editor, Key key) override;

    KeyStream &m_Keys;
    CommandParser m_Parser;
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
