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

void Terminal::PutText(int row, int col, std::string_view text, Style style, Style background)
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

    int attributes = GetAttributes(style, background);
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

int Terminal::GetAttributes(Style style, Style background)
{
    Look look = GetLook(style);
    int attributes = look.bold ? A_BOLD : A_NORMAL;
    if (!has_colors()) {
        return attributes;
    }

    short bg = look.bg != -1 ? look.bg : GetLook(background).bg;

    return attributes | static_cast<int>(COLOR_PAIR(FindPair(look.fg, bg)));
}

short Terminal::FindPair(short fg, short bg)
{
    if (fg == -1 && bg == -1) {
        return 0;
    }

    auto it = m_Pairs.find({fg, bg});
    if (it != m_Pairs.end()) {
        return it->second;
    }

    short pair = static_cast<short>(m_Pairs.size() + 1);
    if (pair >= COLOR_PAIRS) {
        return 0;
    }

    init_pair(pair, fg, bg);
    m_Pairs[{fg, bg}] = pair;

    return pair;
}

Terminal::Look Terminal::GetLook(Style style)
{
    bool rich = COLORS >= 256;
    short fill = rich ? 233 : COLOR_BLACK;
    short inactiveBack = rich ? 234 : COLOR_BLACK;
    short inactiveText = rich ? 245 : COLOR_WHITE;
    short activeText = rich ? 255 : COLOR_WHITE;
    short grey = rich ? 243 : (COLORS >= 16 ? 8 : COLOR_WHITE);
    short cursorLine = rich ? 236 : -1;
    short searchText = rich ? 255 : COLOR_BLACK;
    short searchBack = rich ? 58 : COLOR_YELLOW;
    short currentText = rich ? 234 : COLOR_BLACK;
    short currentBack = rich ? 222 : COLOR_WHITE;

    switch (style) {
    case Style::k_Normal:
        break;

    case Style::k_TabFill:
        return {activeText, fill, false};

    case Style::k_TabActive:
        return {activeText, -1, true};

    case Style::k_TabInactive:
        return {inactiveText, inactiveBack, false};

    case Style::k_TabActiveEdge:
        return {fill, -1, false};

    case Style::k_TabInactiveEdge:
        return {fill, inactiveBack, false};

    case Style::k_LineNumber:
    case Style::k_TabMarker:
        return {grey, -1, false};

    case Style::k_CurrentLineNumber:
        return {-1, -1, true};

    case Style::k_CursorLine:
        return {-1, cursorLine, false};

    case Style::k_Search:
        return {searchText, searchBack, false};

    case Style::k_CurrentSearch:
        return {currentText, currentBack, false};
    }

    return {-1, -1, false};
}

} // namespace Nib
