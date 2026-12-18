#include "View/CursesView.h"
#include "Model/Buffer.h"
#include "Model/Document.h"
#include "Model/DocumentManager.h"
#include "Model/Position.h"
#include "Model/Utf8.h"

#include <algorithm>
#include <filesystem>
#include <vector>

namespace Nib {

CursesView::CursesView(Terminal &terminal, const Editor &editor):
    m_Terminal{terminal},
    m_Editor{editor}
{
}

size_t CursesView::ComputeLineHeight(size_t row, size_t width) const
{
    const Document &document = m_Editor.GetDocument();
    std::vector<Glyph> glyphs = LayoutLine(document.GetBuffer().GetLine(row), width);
    size_t rows = glyphs.empty() ? 1 : glyphs.back().row + 1;
    if (row == document.GetCursor().row) {
        rows = std::max(rows, FindScreenPos(glyphs, document.GetCursor().col, width).row + 1);
    }

    return rows;
}

void CursesView::RestoreTop()
{
    size_t current = m_Editor.GetDocument().GetId();
    if (current == m_ShownId) {
        return;
    }

    m_Tops[m_ShownId] = m_Top;
    m_Top = m_Tops[current];
    m_ShownId = current;
}

void CursesView::ScrollToCursor(size_t height, size_t width)
{
    const Document &document = m_Editor.GetDocument();
    size_t row = document.GetCursor().row;

    size_t lines = document.GetBuffer().GetLineCount();
    m_Top = std::min(m_Top, lines - 1);
    size_t centerDistance = std::max<size_t>(height / 2, 3) - 1;
    if (row < m_Top) {
        m_Top = m_Top - row >= centerDistance ? row - std::min(row, (height - 1) / 2) : row;
        return;
    }

    if (row - m_Top >= height) {
        size_t below = row - (m_Top + height - 1);
        if (below + centerDistance < height) {
            m_Top = row - (height - 1);
        } else {
            size_t above = below > height + 1 ? (height - 1) / 2 : height / 2;
            size_t lastTop = lines > height ? lines - height : 0;
            m_Top = std::min(row - above, lastTop);
        }
    }

    size_t used = 0;
    for (size_t r = m_Top; r <= row; ++r) {
        used += ComputeLineHeight(r, width);
    }

    while (used > height && m_Top < row) {
        used -= ComputeLineHeight(m_Top, width);
        ++m_Top;
    }
}

void CursesView::DrawTabLine(size_t width)
{
    const DocumentManager &documents = m_Editor.GetDocuments();
    size_t count = documents.GetCount();
    size_t current = documents.GetCurrentIndex();

    std::vector<std::string> labels;
    for (size_t i = 0; i < count; ++i) {
        labels.push_back(MakeTabLabel(documents.GetAt(i)));
    }

    size_t first = 0;
    size_t used = 0;
    for (size_t i = 0; i <= current; ++i) {
        used += Utf8::ComputeWidth(labels[i]) + 2;
    }

    while (used > width && first < current) {
        used -= Utf8::ComputeWidth(labels[first]) + 2;
        ++first;
    }

    m_Terminal.PutText(0, 0, std::string(width, ' '), Style::k_TabFill);

    size_t col = 0;
    for (size_t i = first; i < count && col < width; ++i) {
        bool active = i == current;
        Style edge = active ? Style::k_TabActiveEdge : Style::k_TabInactiveEdge;
        m_Terminal.PutText(0, static_cast<int>(col), k_TabLeftEdge, edge);
        ++col;

        m_Terminal.PutText(0, static_cast<int>(col), labels[i], active ? Style::k_TabActive : Style::k_TabInactive);
        col += Utf8::ComputeWidth(labels[i]);

        m_Terminal.PutText(0, static_cast<int>(col), k_TabRightEdge, edge);
        ++col;
    }
}

size_t CursesView::ComputeGutterWidth(size_t width) const
{
    size_t digits = std::to_string(m_Editor.GetDocument().GetBuffer().GetLineCount()).size();
    size_t gutter = std::max(digits, k_MinNumberDigits) + 1;

    return gutter < width ? gutter : 0;
}

void CursesView::DrawText(size_t height, size_t width, size_t gutter)
{
    const Document &document = m_Editor.GetDocument();
    const Buffer &buf = document.GetBuffer();
    Position cur = document.GetCursor();
    size_t screenRow = 0;
    std::vector<Highlight> highlights = CollectHighlights(m_Top, std::min(buf.GetLineCount(), m_Top + height));

    for (size_t r = m_Top; r < buf.GetLineCount() && screenRow < height; ++r) {
        std::vector<Glyph> glyphs = LayoutLine(buf.GetLine(r), width);
        ApplyHighlights(glyphs, r, highlights);
        if (r == cur.row) {
            Position pos = FindScreenPos(glyphs, cur.col, width);
            m_CursorRow = static_cast<int>(k_TextRow + std::min(screenRow + pos.row, height - 1));
            m_CursorCol = static_cast<int>(gutter + pos.col);
        }

        if (gutter > 0) {
            DrawLineNumber(screenRow, r, gutter);
        }

        Style background = r == cur.row ? Style::k_CursorLine : Style::k_Normal;
        size_t h = ComputeLineHeight(r, width);
        for (size_t i = 0; i < h && screenRow < height; ++i, ++screenRow) {
            if (background != Style::k_Normal) {
                m_Terminal.PutText(static_cast<int>(k_TextRow + screenRow), static_cast<int>(gutter), std::string(width, ' '), background);
            }

            DrawGlyphs(screenRow, i, gutter, glyphs, background);
        }
    }

    for (; screenRow < height; ++screenRow) {
        m_Terminal.PutText(static_cast<int>(k_TextRow + screenRow), 0, "~");
    }
}

std::vector<CursesView::Highlight> CursesView::CollectHighlights(size_t first, size_t last) const
{
    std::vector<Highlight> highlights;
    AddSearchHighlights(highlights, first, last);

    return highlights;
}

void CursesView::AddSearchHighlights(std::vector<Highlight> &highlights, size_t first, size_t last) const
{
    const LastSearch &search = m_Editor.GetLastSearch();
    const std::string &pattern = search.GetPattern();
    if (!search.IsHighlighted() || pattern.empty()) {
        return;
    }

    const Document &document = m_Editor.GetDocument();
    for (size_t row = first; row < last; ++row) {
        const std::string &line = document.GetBuffer().GetLine(row);
        for (size_t col = line.find(pattern); col != std::string::npos; col = line.find(pattern, col + pattern.size())) {
            Position from{row, col};
            Style style = from == document.GetCursor() ? Style::k_CurrentSearch : Style::k_Search;
            highlights.push_back({from, {row, col + pattern.size()}, style});
        }
    }
}

void CursesView::DrawLineNumber(size_t screenRow, size_t row, size_t gutter)
{
    size_t cursorRow = m_Editor.GetDocument().GetCursor().row;
    bool current = row == cursorRow;
    size_t distance = row > cursorRow ? row - cursorRow : cursorRow - row;

    std::string number = std::to_string(current ? row + 1 : distance);
    number.insert(0, gutter - 1 - number.size(), ' ');

    Style style = current ? Style::k_CurrentLineNumber : Style::k_LineNumber;
    m_Terminal.PutText(static_cast<int>(k_TextRow + screenRow), 0, number + " ", style);
}

void CursesView::DrawGlyphs(size_t screenRow, size_t row, size_t gutter, const std::vector<Glyph> &glyphs, Style background)
{
    int screen = static_cast<int>(k_TextRow + screenRow);
    std::string run;
    size_t runCol = 0;
    Style runStyle = Style::k_Normal;
    for (const Glyph &glyph : glyphs) {
        if (glyph.row != row) {
            continue;
        }

        if (!run.empty() && glyph.style != runStyle) {
            m_Terminal.PutText(screen, static_cast<int>(gutter + runCol), run, runStyle, background);
            run.clear();
        }

        if (run.empty()) {
            runCol = glyph.col;
            runStyle = glyph.style;
        }

        run += glyph.text;
    }

    if (!run.empty()) {
        m_Terminal.PutText(screen, static_cast<int>(gutter + runCol), run, runStyle, background);
    }
}

void CursesView::DrawStatus(size_t row, size_t width)
{
    int r = static_cast<int>(row);

    if (m_Editor.GetMode() == EditMode::k_CommandLine) {
        const std::string &cmd = m_Editor.GetCommandLine().GetText();
        m_Terminal.PutText(r, 0, cmd);

        m_CursorRow = r;
        m_CursorCol = static_cast<int>(std::min(Utf8::ComputeWidth(cmd), width - 1));
        return;
    }

    const Document &document = m_Editor.GetDocument();
    Position cur = document.GetCursor();
    std::string ruler = std::to_string(cur.row + 1) + "," + std::to_string(cur.col + 1);
    size_t column = Utf8::ComputeColumns(document.GetBuffer().GetLine(cur.row), cur.col) + 1;
    if (column != cur.col + 1) {
        ruler += "-" + std::to_string(column);
    }
    if (document.IsReadOnly()) {
        ruler = "[readonly]  " + ruler;
    }

    std::string status = GetStatusText();
    const std::string &recording = m_Editor.GetStatusLine().GetRecording();
    if (!recording.empty()) {
        status += status.empty() ? recording : " " + recording;
    }

    m_Terminal.PutText(r, 0, status);
    m_Terminal.PutText(r, static_cast<int>(width - std::min(width, ruler.size())), ruler);
}

std::string CursesView::GetStatusText() const
{
    switch (m_Editor.GetMode()) {
    case EditMode::k_Insert:
        return "(>'-')> INSERT <('-'<)";

    case EditMode::k_Replace:
        return "(>'-')> REPLACE <('-'<)";

    case EditMode::k_Normal:
    case EditMode::k_CommandLine:
        break;
    }

    return m_Editor.GetStatusLine().GetMessage();
}

size_t CursesView::DoGetHeight() const
{
    int rows = m_Terminal.GetRows();
    if (rows < 3) {
        return 1;
    }

    return static_cast<size_t>(rows - 2);
}

size_t CursesView::DoGetTop() const
{
    return m_Top;
}

void CursesView::DoScrollTo(size_t top)
{
    m_Top = top;
}

void CursesView::DoNotify()
{
    RestoreTop();

    int rows = m_Terminal.GetRows();
    int cols = m_Terminal.GetCols();
    if (rows < 3 || cols < 1) {
        return;
    }

    size_t height = static_cast<size_t>(rows - 2);
    size_t width = static_cast<size_t>(cols);

    size_t gutter = ComputeGutterWidth(width);
    size_t textWidth = width - gutter;

    m_Terminal.ClearScreen();
    ScrollToCursor(height, textWidth);

    DrawTabLine(width);
    DrawText(height, textWidth, gutter);
    DrawStatus(k_TextRow + height, width);

    m_Terminal.PlaceCursor(m_CursorRow, m_CursorCol);
    m_Terminal.Present();
}

std::string CursesView::MakeTabLabel(const Document &document)
{
    const std::filesystem::path &filename = document.GetFilename();
    std::string name = filename.empty() ? "[No Name]" : filename.filename().string();
    if (Utf8::ComputeWidth(name) > k_MaxTabName) {
        size_t width = 0;
        size_t end = 0;
        while (end < name.size() && width + Utf8::GetCharWidth(name, end) < k_MaxTabName) {
            width += Utf8::GetCharWidth(name, end);
            end = Utf8::FindNextChar(name, end);
        }

        name = name.substr(0, end) + std::string{k_Ellipsis};
    }

    if (document.GetBuffer().IsModified()) {
        name += " " + std::string{k_ModifiedDot};
    }

    return "  " + name + "  ";
}

std::vector<CursesView::Glyph> CursesView::LayoutLine(const std::string &line, size_t width)
{
    std::vector<Glyph> glyphs;
    size_t trailing = line.find_last_not_of(" \t") + 1;
    size_t row = 0;
    size_t col = 0;
    for (size_t i = 0; i < line.size(); i = Utf8::FindNextChar(line, i)) {
        Glyph glyph{i, 0, 0, 1, "?", Style::k_Normal};
        if (line[i] == '\t') {
            size_t column = row * width + col;
            glyph.width = std::min(Utf8::k_TabStop - column % Utf8::k_TabStop, width - col);
            glyph.text = std::string{k_TabMarker} + std::string(glyph.width - 1, ' ');
            glyph.style = Style::k_TabMarker;
        } else if (line[i] == ' ' && i >= trailing) {
            glyph.text = k_TrailingSpaceMarker;
            glyph.style = Style::k_TabMarker;
        } else if (Utf8::DecodeChar(line, i) == k_NonBreakingSpace) {
            glyph.text = k_NonBreakingSpaceMarker;
            glyph.style = Style::k_TabMarker;
        } else if (Utf8::IsPrintable(line, i) && Utf8::GetCharWidth(line, i) <= width) {
            glyph.width = Utf8::GetCharWidth(line, i);
            glyph.text = line.substr(i, Utf8::GetCharLength(line, i));
        }

        if (col + glyph.width > width) {
            ++row;
            col = 0;
        }

        glyph.row = row;
        glyph.col = col;
        glyphs.push_back(glyph);

        col += glyph.width;
        if (col >= width) {
            ++row;
            col = 0;
        }
    }

    return glyphs;
}

void CursesView::ApplyHighlights(std::vector<Glyph> &glyphs, size_t row, const std::vector<Highlight> &highlights)
{
    for (Glyph &glyph : glyphs) {
        Position p{row, glyph.byte};
        for (const Highlight &highlight : highlights) {
            if (highlight.from <= p && p < highlight.to) {
                glyph.style = highlight.style;
            }
        }
    }
}

Position CursesView::FindScreenPos(const std::vector<Glyph> &glyphs, size_t byte, size_t width)
{
    for (const Glyph &glyph : glyphs) {
        if (glyph.byte == byte) {
            return {glyph.row, glyph.col};
        }
    }

    if (glyphs.empty()) {
        return {0, 0};
    }

    const Glyph &last = glyphs.back();
    size_t col = last.col + last.width;
    if (col >= width) {
        return {last.row + 1, 0};
    }

    return {last.row, col};
}

} // namespace Nib
