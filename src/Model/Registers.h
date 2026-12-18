#ifndef REGISTERS_H
#define REGISTERS_H

#include "Model/Region.h"

#include <string>

namespace Nib {

class Registers {
public:
    void Store(std::string text, RegionKind kind);

    const std::string &GetText() const
    {
        return m_Text;
    }

    RegionKind GetKind() const
    {
        return m_Kind;
    }

private:
    std::string m_Text;
    RegionKind m_Kind = RegionKind::k_Charwise;
};

} // namespace Nib

#endif
