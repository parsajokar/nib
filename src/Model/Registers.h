#ifndef REGISTERS_H
#define REGISTERS_H

#include <string>

namespace Nib {

class Registers {
public:
    void Store(std::string text, bool linewise);
    void StoreBlock(std::string text);
    const std::string &GetText() const;
    bool IsLinewise() const;
    bool IsBlockwise() const;

private:
    std::string m_Text;
    bool m_Linewise = false;
    bool m_Blockwise = false;
};

} // namespace Nib

#endif
