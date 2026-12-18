#include "Model/LastSearch.h"

#include <utility>

namespace Nib {

void LastSearch::Set(std::string pattern, bool forward)
{
    m_Pattern = std::move(pattern);
    m_Forward = forward;
}

const std::string &LastSearch::GetPattern() const
{
    return m_Pattern;
}

bool LastSearch::IsForward() const
{
    return m_Forward;
}

} // namespace Nib
