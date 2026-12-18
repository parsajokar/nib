#include "View/Viewport.h"

#include <algorithm>

namespace Nib {

size_t Viewport::GetHeight() const
{
    return std::max<size_t>(DoGetHeight(), 1);
}

size_t Viewport::GetTop() const
{
    return DoGetTop();
}

void Viewport::ScrollTo(size_t top)
{
    DoScrollTo(top);
}

size_t Viewport::GetScrollAmount() const
{
    if (m_ScrollAmount == 0) {
        return std::max<size_t>(GetHeight() / 2, 1);
    }

    return m_ScrollAmount;
}

void Viewport::SetScrollAmount(size_t lines)
{
    m_ScrollAmount = lines;
}

} // namespace Nib
