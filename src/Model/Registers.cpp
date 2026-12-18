#include "Model/Registers.h"

#include <utility>

namespace Nib {

void Registers::Store(std::string text, bool linewise)
{
    m_Text = std::move(text);
    m_Linewise = linewise;
}

const std::string &Registers::GetText() const
{
    return m_Text;
}

bool Registers::IsLinewise() const
{
    return m_Linewise;
}

} // namespace Nib
