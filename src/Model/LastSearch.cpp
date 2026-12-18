#include "Model/LastSearch.h"

#include <utility>

namespace Nib {

void LastSearch::Set(std::string pattern, bool forward)
{
    m_Pattern = std::move(pattern);
    m_Forward = forward;
    m_Highlighted = true;
}

} // namespace Nib
