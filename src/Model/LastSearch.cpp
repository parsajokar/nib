#include "Model/LastSearch.h"

#include <utility>

namespace Nib {

void LastSearch::Set(std::string pattern, bool forward)
{
    m_Pattern = std::move(pattern);
    m_Forward = forward;
    m_Highlighted = true;
}

const std::string &LastSearch::GetPattern() const
{
    return m_Pattern;
}

bool LastSearch::IsForward() const
{
    return m_Forward;
}

bool LastSearch::IsHighlighted() const
{
    return m_Highlighted;
}

void LastSearch::ShowHighlight()
{
    m_Highlighted = true;
}

void LastSearch::HideHighlight()
{
    m_Highlighted = false;
}

} // namespace Nib
