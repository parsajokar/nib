#include "Model/Registers.h"

#include <utility>

namespace Nib {

void Registers::Store(std::string text, bool linewise)
{
    m_Text = std::move(text);
    m_Linewise = linewise;
    m_Blockwise = false;
}

void Registers::StoreBlock(std::string text)
{
    m_Text = std::move(text);
    m_Linewise = false;
    m_Blockwise = true;
}

const std::string &Registers::GetText() const
{
    return m_Text;
}

bool Registers::IsLinewise() const
{
    return m_Linewise;
}

bool Registers::IsBlockwise() const
{
    return m_Blockwise;
}

} // namespace Nib
