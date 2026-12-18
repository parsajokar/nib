#include "Model/UndoHistory.h"

#include <utility>

namespace Nib {

void UndoHistory::Record(std::unique_ptr<Change> change, Position cursorBefore)
{
    if (m_Open.changes.empty()) {
        m_Open.cursor = cursorBefore;
    }

    m_Open.changes.push_back(std::move(change));
}

void UndoHistory::CloseGroup()
{
    if (m_Open.changes.empty()) {
        return;
    }

    m_Groups.push_back(std::move(m_Open));
    m_Open = Group{};
}

bool UndoHistory::CanUndo() const
{
    return !m_Groups.empty();
}

Position UndoHistory::Undo(Buffer &buffer)
{
    auto &changes = m_Groups.back().changes;
    Position cursor = m_Groups.back().cursor;

    for (auto it = changes.rbegin(); it != changes.rend(); ++it) {
        (*it)->Revert(buffer);
    }
    m_Groups.pop_back();

    return cursor;
}

} // namespace Nib
