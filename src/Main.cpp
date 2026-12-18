#include "Controller/Controller.h"
#include "Controller/CursesInput.h"
#include "Model/Editor.h"
#include "View/CursesView.h"
#include "View/Terminal.h"

#include <string>

int main(int argc, char *argv[])
{
    Nib::Editor editor{argc > 1 ? argv[1] : std::string{}};

    Nib::Terminal terminal;
    Nib::CursesView view{terminal, editor};
    editor.Attach(&view);

    Nib::CursesInput input{terminal};
    Nib::Controller controller{editor, input, view};
    controller.Run();

    editor.Detach(&view);

    return 0;
}
