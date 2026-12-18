#include "Model/Registers.h"

#include <utility>

namespace Nib {

void Registers::Store(std::string text, RegionKind kind)
{
    m_Text = std::move(text);
    m_Kind = kind;
}

} // namespace Nib
