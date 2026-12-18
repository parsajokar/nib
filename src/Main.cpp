#include "Controller/Controller.h"
#include "Controller/CursesInput.h"
#include "Model/Editor.h"
#include "View/CursesView.h"
#include "View/Terminal.h"

#include <clocale>
#include <filesystem>
#include <vector>

int main(int argc, char *argv[])
{
    std::setlocale(LC_ALL, "");

    std::vector<std::filesystem::path> filenames(argv + 1, argv + argc);
    Nib::Editor editor{filenames};

    Nib::Terminal terminal;
    Nib::CursesView view{terminal, editor};
    editor.Attach(&view);

    Nib::CursesInput input{terminal};
    Nib::Controller controller{editor, input, view};
    controller.Run();

    editor.Detach(&view);

    return 0;
}
