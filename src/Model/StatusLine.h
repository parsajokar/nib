#ifndef STATUS_LINE_H
#define STATUS_LINE_H

#include "Model/Observer.h"

#include <string>

namespace Nib {

class StatusLine {
public:
    explicit StatusLine(Subject &subject);

    const std::string &GetMessage() const
    {
        return m_Message;
    }

    const std::string &GetRecording() const
    {
        return m_Recording;
    }

    void ShowMessage(std::string message);
    void ClearMessage();
    void ShowRecording(char reg);
    void HideRecording();

private:
    Subject &m_Subject;
    std::string m_Message;
    std::string m_Recording;
};

} // namespace Nib

#endif
