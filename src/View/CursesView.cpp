#include "View/CursesView.h"
#include "Model/Buffer.h"
#include "Model/Document.h"
#include "Model/Keys.h"
#include "Model/Position.h"

#include <algorithm>

namespace Nib {

CursesView::CursesView(Terminal &terminal, const Editor &editor):
    m_Terminal{terminal},
    m_Editor{editor}
{
}

size_t CursesView::ComputeCursorDisplayCol() const
{
    const Document &document = m_Editor.GetDocument();
    Position cur = document.GetCursor();
    return ComputeDisplayWidth(document.GetBuffer().GetLine(cur.row), cur.col);
}

size_t CursesView::ComputeLineHeight(size_t row, size_t width) const
{
    const Document &document = m_Editor.GetDocument();
    const std::string &s = document.GetBuffer().GetLine(row);
    size_t cells = ComputeDisplayWidth(s, s.size());
    if (row == document.GetCursor().row) {
        cells = std::max(cells, ComputeCursorDisplayCol() + 1);
    }

    return CountScreenRows(cells, width);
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

void CursesView::DrawText(size_t height, size_t width)
{
    const Document &document = m_Editor.GetDocument();
    const Buffer &buf = document.GetBuffer();
    Position cur = document.GetCursor();
    size_t screenRow = 0;

    for (size_t r = m_Top; r < buf.GetLineCount() && screenRow < height; ++r) {
        if (r == cur.row) {
            size_t dc = ComputeCursorDisplayCol();
            m_CursorRow = static_cast<int>(std::min(screenRow + dc / width, height - 1));
            m_CursorCol = static_cast<int>(dc % width);
        }

        std::string text = ExpandLine(buf.GetLine(r));
        size_t h = ComputeLineHeight(r, width);
        for (size_t i = 0; i < h && screenRow < height; ++i, ++screenRow) {
            if (i * width < text.size()) {
                m_Terminal.PutText(static_cast<int>(screenRow), 0, text.substr(i * width, width));
            }
        }
    }

    for (; screenRow < height; ++screenRow) {
        m_Terminal.PutText(static_cast<int>(screenRow), 0, "~");
    }
}

void CursesView::DrawStatus(size_t row, size_t width)
{
    int r = static_cast<int>(row);

    if (m_Editor.GetMode() == EditMode::k_CommandLine) {
        const std::string &cmd = m_Editor.GetCommandLine().GetText();
        m_Terminal.PutText(r, 0, cmd);

        m_CursorRow = r;
        m_CursorCol = static_cast<int>(std::min(cmd.size(), width - 1));
        return;
    }

    const Document &document = m_Editor.GetDocument();
    Position cur = document.GetCursor();
    std::string ruler = std::to_string(cur.row + 1) + "," + std::to_string(cur.col + 1);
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
    if (rows < 2) {
        return 1;
    }

    return static_cast<size_t>(rows - 1);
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
    if (rows < 2 || cols < 1) {
        return;
    }

    size_t height = static_cast<size_t>(rows - 1);
    size_t width = static_cast<size_t>(cols);

    m_Terminal.ClearScreen();
    ScrollToCursor(height, width);

    DrawText(height, width);
    DrawStatus(height, width);

    m_Terminal.PlaceCursor(m_CursorRow, m_CursorCol);
    m_Terminal.Present();
}

size_t CursesView::ComputeDisplayWidth(const std::string &s, size_t bytes)
{
    size_t cells = 0;
    for (size_t i = 0; i < bytes && i < s.size(); ++i) {
        cells = s[i] == '\t' ? (cells / k_TabStop + 1) * k_TabStop : cells + 1;
    }

    return cells;
}

std::string CursesView::ExpandLine(const std::string &s)
{
    std::string out;
    for (char c : s) {
        if (c == '\t') {
            out.append(k_TabStop - out.size() % k_TabStop, ' ');
        } else {
            out += Keys::IsPrintable(c) ? c : '?';
        }
    }

    return out;
}

size_t CursesView::CountScreenRows(size_t cells, size_t width)
{
    return std::max<size_t>(1, (cells + width - 1) / width);
}

} // namespace Nib
