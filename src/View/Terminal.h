#ifndef TERMINAL_H
#define TERMINAL_H

#include "Model/Keys.h"

#include <string_view>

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
    k_TabMarker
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
    void PutText(int row, int col, std::string_view text, Style style = Style::k_Normal);
    void PlaceCursor(int row, int col);
    void Present();

private:
    static void InitStyles();
    static int GetStyleAttributes(Style style);
};

} // namespace Nib

#endif
