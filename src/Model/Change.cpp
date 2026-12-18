#include "Model/Change.h"

#include <utility>

namespace Nib {

void Change::Apply(Buffer &buffer)
{
    DoApply(buffer);
}

void Change::Revert(Buffer &buffer)
{
    DoRevert(buffer);
}

InsertTextChange::InsertTextChange(Position at, std::string text):
    m_At{at},
    m_Text{std::move(text)},
    m_End{at}
{
}

Position InsertTextChange::GetEnd() const
{
    return m_End;
}

void InsertTextChange::DoApply(Buffer &buffer)
{
    m_End = buffer.InsertText(m_At, m_Text);
}

void InsertTextChange::DoRevert(Buffer &buffer)
{
    buffer.EraseText(m_At, m_End);
}

EraseTextChange::EraseTextChange(Position from, Position to):
    m_From{from},
    m_To{to}
{
}

const std::string &EraseTextChange::GetErased() const
{
    return m_Erased;
}

void EraseTextChange::DoApply(Buffer &buffer)
{
    m_Erased = buffer.EraseText(m_From, m_To);
}

void EraseTextChange::DoRevert(Buffer &buffer)
{
    buffer.InsertText(m_From, m_Erased);
}

} // namespace Nib
