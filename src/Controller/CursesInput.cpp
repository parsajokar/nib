#include "Controller/CursesInput.h"

namespace Nib {

CursesInput::CursesInput(Terminal &terminal):
    m_Terminal{terminal}
{
}

Key CursesInput::DoReadKey()
{
    return m_Terminal.ReadKey();
}

} // namespace Nib
