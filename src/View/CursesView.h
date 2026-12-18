#ifndef CURSES_VIEW_H
#define CURSES_VIEW_H

#include "Model/Editor.h"
#include "Model/Observer.h"
#include "Model/Position.h"
#include "View/Terminal.h"
#include "View/Viewport.h"

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Nib {

class CursesView : public Observer, public Viewport {
public:
    CursesView(Terminal &terminal, const Editor &editor);

private:
    static constexpr size_t k_TextRow = 1;
    static constexpr size_t k_MaxTabName = 18;
    static constexpr size_t k_MinNumberDigits = 3;
    static constexpr size_t k_MinSplitWidth = 3;
    static constexpr std::string_view k_TabLeftEdge = "\uE0BC";
    static constexpr std::string_view k_TabRightEdge = "\uE0BE";
    static constexpr std::string_view k_ModifiedDot = "\uF444";
    static constexpr std::string_view k_Ellipsis = "\u2026";
    static constexpr std::string_view k_TabSeparator = " | ";
    static constexpr std::string_view k_PaneSeparator = "\u2502";
    static constexpr std::string_view k_TabMarker = "\u2192";
    static constexpr std::string_view k_TrailingSpaceMarker = "\u00B7";
    static constexpr std::string_view k_NonBreakingSpaceMarker = "\u2591";
    static constexpr char32_t k_NonBreakingSpace = 0xA0;

    struct Glyph {
        size_t byte;
        size_t row;
        size_t col;
        size_t width;
        std::string text;
        Style style;
    };

    struct Highlight {
        Position from;
        Position to;
        Style style;
    };

    void DoNotify() override;
    size_t DoGetHeight() const override;
    size_t DoGetTop() const override;
    void DoScrollTo(size_t top) override;

    void ScrollToCursor(const Document &document, size_t height, size_t width);
    void DrawTabLine(size_t width);
    void DrawPane(const Document &document, size_t left, size_t width, size_t height, bool focused);
    std::vector<Highlight> CollectHighlights(const Document &document, size_t first, size_t last, bool focused) const;
    void AddSearchHighlights(std::vector<Highlight> &highlights, const Document &document, size_t first, size_t last, bool focused) const;
    void DrawLineNumber(const Document &document, size_t screenRow, size_t row, size_t left, size_t gutter);
    void DrawGlyphs(size_t screenRow, size_t row, size_t left, const std::vector<Glyph> &glyphs, Style background);
    void DrawStatus(size_t row, size_t width);
    std::string GetStatusText() const;

    static std::vector<Glyph> LayoutLine(std::string_view line, size_t width);
    static void ApplyHighlights(std::vector<Glyph> &glyphs, size_t row, const std::vector<Highlight> &highlights);
    static Style FindHighlightStyle(const std::vector<Highlight> &highlights, Position p, Style style);
    static Position FindScreenPos(const std::vector<Glyph> &glyphs, size_t byte, size_t width);
    static size_t ComputeLineHeight(const Document &document, size_t row, size_t width);
    static size_t ComputeGutterWidth(const Document &document, size_t width);
    static std::string MakeTabName(const Document &document, std::optional<size_t> number);
    static std::optional<size_t> FindPickNumber(const std::vector<size_t> &targets, size_t index);

    Terminal &m_Terminal;
    const Editor &m_Editor;
    std::map<size_t, size_t> m_Tops;
    int m_CursorRow = 0;
    int m_CursorCol = 0;
};

} // namespace Nib

#endif
