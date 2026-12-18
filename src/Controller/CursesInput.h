#ifndef CURSES_INPUT_H
#define CURSES_INPUT_H

#include "Controller/Input.h"
#include "Model/Keys.h"
#include "View/Terminal.h"

#include <optional>

namespace Nib {

class CursesInput : public InputSource {
public:
    explicit CursesInput(Terminal &terminal);

private:
    std::optional<Key> DoReadKey() override;

    Terminal &m_Terminal;
};

} // namespace Nib

#endif
