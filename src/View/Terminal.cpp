#include "View/Terminal.h"
#include "Model/Utf8.h"

#include <ncurses.h>
#include <algorithm>
#include <cstdlib>
#include <limits>
#include <poll.h>
#include <termios.h>
#include <unistd.h>

namespace Nib {

Terminal::Terminal()
{
    std::optional<Theme> theme = QueryTheme();

    initscr();
    raw();
    noecho();
    nonl();
    keypad(stdscr, TRUE);
    set_escdelay(25);

    if (has_colors()) {
        start_color();
        use_default_colors();
        InitPalette(theme);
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

std::optional<Key> Terminal::ReadKey()
{
    wint_t ch = 0;
    int result = wget_wch(stdscr, &ch);
    if (result == ERR) {
        return std::nullopt;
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
            return std::nullopt;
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

Terminal::Look Terminal::GetLook(Style style) const
{
    bool rich = COLORS >= 256;
    short searchText = rich ? 255 : COLOR_BLACK;
    short searchBack = rich ? 58 : COLOR_YELLOW;
    short currentText = rich ? 234 : COLOR_BLACK;
    short currentBack = rich ? 222 : COLOR_WHITE;
    short visualText = rich ? -1 : COLOR_BLACK;

    switch (style) {
    case Style::k_Normal:
        break;

    case Style::k_TabFill:
        return {-1, m_Fill, false};

    case Style::k_TabActive:
        return {-1, -1, true};

    case Style::k_TabInactive:
        return {m_InactiveText, m_InactiveBack, false};

    case Style::k_TabActiveEdge:
        return {m_Fill, -1, false};

    case Style::k_TabInactiveEdge:
        return {m_Fill, m_InactiveBack, false};

    case Style::k_LineNumber:
    case Style::k_TabMarker:
    case Style::k_PaneSeparator:
        return {m_Grey, -1, false};

    case Style::k_CurrentLineNumber:
        return {-1, -1, true};

    case Style::k_CursorLine:
        return {-1, m_CursorLine, false};

    case Style::k_Search:
        return {searchText, searchBack, false};

    case Style::k_CurrentSearch:
        return {currentText, currentBack, false};

    case Style::k_Visual:
        return {visualText, m_Visual, false};
    }

    return {-1, -1, false};
}

void Terminal::InitPalette(std::optional<Theme> theme)
{
    bool rich = COLORS >= 256;
    m_Fill = rich ? 234 : COLOR_BLACK;
    m_InactiveBack = rich ? 236 : COLOR_BLACK;
    m_InactiveText = rich ? 245 : COLOR_WHITE;
    m_Grey = rich ? 243 : (COLORS >= 16 ? 8 : COLOR_WHITE);
    m_CursorLine = rich ? 236 : -1;
    m_Visual = rich ? 239 : COLOR_WHITE;
    if (!rich || !theme) {
        return;
    }

    Rgb fg = theme->fg;
    Rgb bg = theme->bg;
    int away = bg.r + bg.g + bg.b < fg.r + fg.g + fg.b ? -1 : 1;
    m_Fill = FindNearestColor(Shade(bg, k_FillShade * away));
    if (m_Fill == FindNearestColor(bg)) {
        m_Fill = FindNearestColor(Mix(bg, fg, k_FallbackFillMix));
    }

    m_InactiveBack = FindNearestColor(Mix(bg, fg, k_RaisedMix));
    m_InactiveText = FindNearestColor(Mix(bg, fg, 0.55));
    m_Grey = FindNearestColor(Mix(bg, fg, 0.45));
    m_CursorLine = FindNearestColor(Mix(bg, fg, k_RaisedMix));
    m_Visual = FindNearestColor(Mix(bg, fg, k_VisualMix));
}

std::optional<Terminal::Theme> Terminal::QueryTheme()
{
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        return std::nullopt;
    }

    termios saved{};
    if (tcgetattr(STDIN_FILENO, &saved) != 0) {
        return std::nullopt;
    }

    termios quiet = saved;
    quiet.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
    tcsetattr(STDIN_FILENO, TCSANOW, &quiet);

    std::string query = "\033]10;?\033\\\033]11;?\033\\\033[c";
    std::string reply;
    if (write(STDOUT_FILENO, query.data(), query.size()) == static_cast<ssize_t>(query.size())) {
        pollfd input{STDIN_FILENO, POLLIN, 0};
        while (poll(&input, 1, k_QueryTimeoutMs) > 0) {
            char chunk[256];
            ssize_t n = read(STDIN_FILENO, chunk, sizeof chunk);
            if (n <= 0) {
                break;
            }

            reply.append(chunk, static_cast<size_t>(n));
            size_t attributes = reply.find("\033[?");
            if (attributes != std::string::npos && reply.find('c', attributes) != std::string::npos) {
                break;
            }
        }
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &saved);

    std::optional<Rgb> fg = ParseColor(reply, "\033]10;rgb:");
    std::optional<Rgb> bg = ParseColor(reply, "\033]11;rgb:");
    if (!fg || !bg) {
        return std::nullopt;
    }

    return Theme{*fg, *bg};
}

std::optional<Terminal::Rgb> Terminal::ParseColor(const std::string &reply, std::string_view prefix)
{
    size_t start = reply.find(prefix);
    if (start == std::string::npos) {
        return std::nullopt;
    }

    int channels[3];
    size_t pos = start + prefix.size();
    for (int &channel : channels) {
        size_t end = reply.find_first_not_of("0123456789abcdefABCDEF", pos);
        if (end == std::string::npos || end == pos) {
            return std::nullopt;
        }

        channel = ParseChannel(reply.substr(pos, end - pos));
        pos = end + 1;
    }

    return Rgb{channels[0], channels[1], channels[2]};
}

int Terminal::ParseChannel(const std::string &hex)
{
    long value = std::strtol(hex.c_str(), nullptr, 16);
    long max = (1L << (4 * std::min<size_t>(hex.size(), 4))) - 1;

    return static_cast<int>(value * 255 / max);
}

Terminal::Rgb Terminal::Shade(Rgb color, int amount)
{
    return {
        std::clamp(color.r + amount, 0, 255),
        std::clamp(color.g + amount, 0, 255),
        std::clamp(color.b + amount, 0, 255)
    };
}

Terminal::Rgb Terminal::Mix(Rgb from, Rgb to, double t)
{
    return {
        static_cast<int>(from.r + (to.r - from.r) * t),
        static_cast<int>(from.g + (to.g - from.g) * t),
        static_cast<int>(from.b + (to.b - from.b) * t)
    };
}

short Terminal::FindNearestColor(Rgb color)
{
    short best = 16;
    int bestDistance = std::numeric_limits<int>::max();
    for (int index = 16; index < 256; ++index) {
        Rgb candidate = GetColorRgb(index);
        int dr = candidate.r - color.r;
        int dg = candidate.g - color.g;
        int db = candidate.b - color.b;
        int distance = dr * dr + dg * dg + db * db;
        if (distance < bestDistance) {
            bestDistance = distance;
            best = static_cast<short>(index);
        }
    }

    return best;
}

Terminal::Rgb Terminal::GetColorRgb(int index)
{
    if (index >= 232) {
        int level = 8 + (index - 232) * 10;
        return {level, level, level};
    }

    int cube = index - 16;
    int levels[] = {0, 95, 135, 175, 215, 255};

    return {levels[cube / 36], levels[cube / 6 % 6], levels[cube % 6]};
}

} // namespace Nib
