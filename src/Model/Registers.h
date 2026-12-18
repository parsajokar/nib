#ifndef REGISTERS_H
#define REGISTERS_H

#include <string>

namespace Nib {

class Registers {
public:
    void Store(std::string text, bool linewise);
    const std::string &GetText() const;
    bool IsLinewise() const;

private:
    std::string m_Text;
    bool m_Linewise = false;
};

} // namespace Nib

#endif
