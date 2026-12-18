#include "View/Terminal.h"

#include <ncurses.h>
#include <algorithm>

namespace Nib {

Terminal::Terminal()
{
    initscr();
    raw();
    noecho();
    nonl();
    keypad(stdscr, TRUE);
    set_escdelay(25);
}

Terminal::~Terminal()
{
    endwin();
}

int Terminal::GetRows() const
{
    return LINES;
}

int Terminal::GetCols() const
{
    return COLS;
}

Key Terminal::ReadKey()
{
    int ch = wgetch(stdscr);

    switch (ch) {
    case ERR:
        return Keys::k_None;

    case KEY_RESIZE:
        return Keys::k_Resize;

    case KEY_BACKSPACE:
    case 127:
    case 8:
        return Keys::k_Backspace;

    case KEY_ENTER:
    case '\r':
    case '\n':
        return Keys::k_Enter;

    default:
        break;
    }

    return ch >= KEY_MIN ? Keys::k_None : ch;
}

void Terminal::ClearScreen()
{
    werase(stdscr);
}

void Terminal::PutText(int row, int col, std::string_view text)
{
    if (row < 0 || row >= LINES || col < 0 || col >= COLS) {
        return;
    }

    int len = std::min<int>(static_cast<int>(text.size()), COLS - col);
    mvwaddnstr(stdscr, row, col, text.data(), len);
}

void Terminal::PlaceCursor(int row, int col)
{
    wmove(stdscr, row, col);
}

void Terminal::Present()
{
    wrefresh(stdscr);
}

} // namespace Nib
