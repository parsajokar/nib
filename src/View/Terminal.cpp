#include "View/Terminal.h"
#include "Model/Utf8.h"

#include <ncurses.h>
#include <string>

namespace Nib {

Terminal::Terminal()
{
    initscr();
    raw();
    noecho();
    nonl();
    keypad(stdscr, TRUE);
    set_escdelay(25);

    if (has_colors()) {
        start_color();
        use_default_colors();
        InitStyles();
    }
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
    wint_t ch = 0;
    int result = wget_wch(stdscr, &ch);
    if (result == ERR) {
        return Keys::k_None;
    }

    if (result == KEY_CODE_YES) {
        switch (ch) {
        case KEY_RESIZE:
            return Keys::k_Resize;

        case KEY_BACKSPACE:
            return Keys::k_Backspace;

        case KEY_ENTER:
            return Keys::k_Enter;

        default:
            return Keys::k_None;
        }
    }

    switch (ch) {
    case 127:
    case 8:
        return Keys::k_Backspace;

    case '\r':
    case '\n':
        return Keys::k_Enter;

    default:
        break;
    }

    return static_cast<Key>(ch);
}

void Terminal::ClearScreen()
{
    werase(stdscr);
}

void Terminal::PutText(int row, int col, std::string_view text, Style style)
{
    if (row < 0 || row >= LINES || col < 0 || col >= COLS) {
        return;
    }

    std::string line{text};
    size_t room = static_cast<size_t>(COLS - col);
    size_t cols = 0;
    size_t len = 0;
    while (len < line.size()) {
        size_t width = Utf8::GetCharWidth(line, len);
        if (cols + width > room) {
            break;
        }

        cols += width;
        len = Utf8::FindNextChar(line, len);
    }

    int attributes = GetStyleAttributes(style);
    wattron(stdscr, attributes);
    mvwaddnstr(stdscr, row, col, text.data(), static_cast<int>(len));
    wattroff(stdscr, attributes);
}

void Terminal::PlaceCursor(int row, int col)
{
    wmove(stdscr, row, col);
}

void Terminal::Present()
{
    wrefresh(stdscr);
}

void Terminal::InitStyles()
{
    bool rich = COLORS >= 256;
    short fill = rich ? 233 : COLOR_BLACK;
    short inactiveBack = rich ? 234 : COLOR_BLACK;
    short inactiveText = rich ? 245 : COLOR_WHITE;
    short activeText = rich ? 255 : COLOR_WHITE;
    short lineNumber = rich ? 243 : (COLORS >= 16 ? 8 : COLOR_WHITE);

    init_pair(static_cast<short>(Style::k_TabFill), activeText, fill);
    init_pair(static_cast<short>(Style::k_TabActive), activeText, -1);
    init_pair(static_cast<short>(Style::k_TabInactive), inactiveText, inactiveBack);
    init_pair(static_cast<short>(Style::k_TabActiveEdge), fill, -1);
    init_pair(static_cast<short>(Style::k_TabInactiveEdge), fill, inactiveBack);
    init_pair(static_cast<short>(Style::k_LineNumber), lineNumber, -1);
    init_pair(static_cast<short>(Style::k_CurrentLineNumber), -1, -1);
    init_pair(static_cast<short>(Style::k_TabMarker), lineNumber, -1);
}

int Terminal::GetStyleAttributes(Style style)
{
    if (style == Style::k_Normal) {
        return A_NORMAL;
    }

    int attributes = has_colors() ? static_cast<int>(COLOR_PAIR(static_cast<int>(style))) : A_NORMAL;
    if (style == Style::k_TabActive || style == Style::k_CurrentLineNumber) {
        attributes |= A_BOLD;
    }

    return attributes;
}

} // namespace Nib
