#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "Controller/Input.h"
#include "Controller/KeyStream.h"
#include "Controller/Mode.h"
#include "Model/Editor.h"
#include "View/Viewport.h"

namespace Nib {

class Controller {
public:
    Controller(Editor &editor, InputSource &input, Viewport &viewport);

    void Run();

private:
    Mode &GetCurrentMode();

    Editor &m_Editor;
    KeyStream m_Keys;
    CommandParser m_Parser;
    NormalMode m_Normal;
    VisualMode m_Visual;
    InsertMode m_Insert;
    ReplaceMode m_Replace;
    CommandLineMode m_CommandLine;
};

} // namespace Nib

#endif
