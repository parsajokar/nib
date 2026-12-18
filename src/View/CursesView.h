#ifndef CURSES_VIEW_H
#define CURSES_VIEW_H

#include "Model/Editor.h"
#include "Model/Observer.h"
#include "View/Terminal.h"
#include "View/Viewport.h"

#include <cstddef>
#include <map>
#include <string>

namespace Nib {

class CursesView : public Observer, public Viewport {
public:
    CursesView(Terminal &terminal, const Editor &editor);

private:
    static constexpr size_t k_TabStop = 8;

    void DoNotify() override;
    size_t DoGetHeight() const override;
    size_t DoGetTop() const override;
    void DoScrollTo(size_t top) override;

    size_t ComputeLineHeight(size_t row, size_t width) const;
    size_t ComputeCursorDisplayCol() const;
    void RestoreTop();
    void ScrollToCursor(size_t height, size_t width);
    void DrawText(size_t height, size_t width);
    void DrawStatus(size_t row, size_t width);
    std::string GetStatusText() const;

    static size_t ComputeDisplayWidth(const std::string &s, size_t bytes);
    static std::string ExpandLine(const std::string &s);
    static size_t CountScreenRows(size_t cells, size_t width);

    Terminal &m_Terminal;
    const Editor &m_Editor;
    size_t m_Top = 0;
    size_t m_ShownId = 0;
    std::map<size_t, size_t> m_Tops;
    int m_CursorRow = 0;
    int m_CursorCol = 0;
};

} // namespace Nib

#endif
