#ifndef TERMINAL_H
#define TERMINAL_H

#include "Model/Keys.h"

#include <map>
#include <string_view>
#include <utility>

namespace Nib {

enum class Style {
    k_Normal,
    k_TabFill,
    k_TabActive,
    k_TabInactive,
    k_TabActiveEdge,
    k_TabInactiveEdge,
    k_LineNumber,
    k_CurrentLineNumber,
    k_TabMarker,
    k_CursorLine,
    k_Search,
    k_CurrentSearch
};

class Terminal {
public:
    Terminal();
    ~Terminal();
    Terminal(const Terminal &) = delete;
    Terminal &operator=(const Terminal &) = delete;

    int GetRows() const;
    int GetCols() const;

    Key ReadKey();

    void ClearScreen();
    void PutText(int row, int col, std::string_view text, Style style = Style::k_Normal, Style background = Style::k_Normal);
    void PlaceCursor(int row, int col);
    void Present();

private:
    struct Look {
        short fg;
        short bg;
        bool bold;
    };

    int GetAttributes(Style style, Style background);
    short FindPair(short fg, short bg);

    static Look GetLook(Style style);

    std::map<std::pair<short, short>, short> m_Pairs;
};

} // namespace Nib

#endif
