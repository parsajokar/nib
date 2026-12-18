#include "Model/StatusLine.h"

#include <utility>

namespace Nib {

StatusLine::StatusLine(Subject &subject):
    m_Subject{subject}
{
}

const std::string &StatusLine::GetMessage() const
{
    return m_Message;
}

const std::string &StatusLine::GetRecording() const
{
    return m_Recording;
}

void StatusLine::ShowMessage(std::string message)
{
    m_Message = std::move(message);

    m_Subject.NotifyObservers();
}

void StatusLine::ClearMessage()
{
    m_Message.clear();

    m_Subject.NotifyObservers();
}

void StatusLine::ShowRecording(char reg)
{
    m_Recording = std::string{"recording @"} + reg;

    m_Subject.NotifyObservers();
}

void StatusLine::HideRecording()
{
    m_Recording.clear();

    m_Subject.NotifyObservers();
}

} // namespace Nib
