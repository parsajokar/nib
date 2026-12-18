#ifndef TERMINAL_H
#define TERMINAL_H

#include "Model/Keys.h"

#include <map>
#include <optional>
#include <string>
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
    k_CurrentSearch,
    k_PaneSeparator,
    k_Visual
};

class Terminal {
public:
    Terminal();
    ~Terminal();
    Terminal(const Terminal &) = delete;
    Terminal &operator=(const Terminal &) = delete;

    int GetRows() const;
    int GetCols() const;

    std::optional<Key> ReadKey();

    void ClearScreen();
    void PutText(int row, int col, std::string_view text, Style style = Style::k_Normal, Style background = Style::k_Normal);
    void PlaceCursor(int row, int col);
    void Present();

private:
    static constexpr int k_FillShade = 10;
    static constexpr double k_RaisedMix = 0.06;
    static constexpr double k_FallbackFillMix = 0.12;
    static constexpr double k_VisualMix = 0.2;
    static constexpr int k_QueryTimeoutMs = 300;

    struct Look {
        short fg;
        short bg;
        bool bold;
    };

    struct Rgb {
        int r;
        int g;
        int b;
    };

    struct Theme {
        Rgb fg;
        Rgb bg;
    };

    void InitPalette(std::optional<Theme> theme);
    int GetAttributes(Style style, Style background);
    short FindPair(short fg, short bg);
    Look GetLook(Style style) const;

    static std::optional<Theme> QueryTheme();
    static std::optional<Rgb> ParseColor(const std::string &reply, std::string_view prefix);
    static int ParseChannel(const std::string &hex);
    static Rgb Shade(Rgb color, int amount);
    static Rgb Mix(Rgb from, Rgb to, double t);
    static short FindNearestColor(Rgb color);
    static Rgb GetColorRgb(int index);

    std::map<std::pair<short, short>, short> m_Pairs;
    short m_Fill = -1;
    short m_InactiveBack = -1;
    short m_InactiveText = -1;
    short m_Grey = -1;
    short m_CursorLine = -1;
    short m_Visual = -1;
};

} // namespace Nib

#endif
