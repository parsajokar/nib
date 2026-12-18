#ifndef CURSES_INPUT_H
#define CURSES_INPUT_H

#include "Controller/Input.h"
#include "Model/Keys.h"
#include "View/Terminal.h"

namespace Nib {

class CursesInput : public InputSource {
public:
    explicit CursesInput(Terminal &terminal);

private:
    Key DoReadKey() override;

    Terminal &m_Terminal;
};

} // namespace Nib

#endif
