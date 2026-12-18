#ifndef COMMAND_LINE_H
#define COMMAND_LINE_H

#include "Model/Observer.h"

#include <string>

namespace Nib {

class CommandLine {
public:
    explicit CommandLine(Subject &subject);

    const std::string &GetText() const
    {
        return m_Text;
    }

    bool HasTyped() const
    {
        return m_Text.size() > 1;
    }

    void Open(char prefix);
    void Type(const std::string &text);
    void Erase();
    std::string Close();

private:
    Subject &m_Subject;
    std::string m_Text;
};

} // namespace Nib

#endif
