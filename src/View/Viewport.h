#ifndef VIEWPORT_H
#define VIEWPORT_H

#include <cstddef>

namespace Nib {

class Viewport {
public:
    size_t GetHeight() const;
    size_t GetTop() const;
    void ScrollTo(size_t top);
    size_t GetScrollAmount() const;

    void SetScrollAmount(size_t lines)
    {
        m_ScrollAmount = lines;
    }

    virtual ~Viewport() = default;

private:
    virtual size_t DoGetHeight() const = 0;
    virtual size_t DoGetTop() const = 0;
    virtual void DoScrollTo(size_t top) = 0;

    size_t m_ScrollAmount = 0;
};

} // namespace Nib

#endif
