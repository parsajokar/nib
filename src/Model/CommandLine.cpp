#include "Model/CommandLine.h"
#include "Model/Utf8.h"

namespace Nib {

CommandLine::CommandLine(Subject &subject):
    m_Subject{subject}
{
}

const std::string &CommandLine::GetText() const
{
    return m_Text;
}

bool CommandLine::HasTyped() const
{
    return m_Text.size() > 1;
}

void CommandLine::Open(char prefix)
{
    m_Text = std::string(1, prefix);

    m_Subject.NotifyObservers();
}

void CommandLine::Type(const std::string &text)
{
    m_Text += text;

    m_Subject.NotifyObservers();
}

void CommandLine::Erase()
{
    m_Text.erase(Utf8::FindPrevChar(m_Text, m_Text.size()));

    m_Subject.NotifyObservers();
}

std::string CommandLine::Close()
{
    std::string typed = m_Text.empty() ? "" : m_Text.substr(1);
    m_Text.clear();

    m_Subject.NotifyObservers();

    return typed;
}

} // namespace Nib
