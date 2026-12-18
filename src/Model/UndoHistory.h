#ifndef UNDO_HISTORY_H
#define UNDO_HISTORY_H

#include "Model/Buffer.h"
#include "Model/Change.h"
#include "Model/Position.h"

#include <memory>
#include <vector>

namespace Nib {

class UndoHistory {
public:
    void Record(std::unique_ptr<Change> change, Position cursorBefore);
    void CloseGroup();

    bool CanUndo() const
    {
        return !m_Groups.empty();
    }

    bool CanRedo() const
    {
        return !m_Undone.empty();
    }

    Position Undo(Buffer &buffer);
    Position Redo(Buffer &buffer);

private:
    struct Group {
        Position cursor;
        std::vector<std::unique_ptr<Change>> changes;
    };

    std::vector<Group> m_Groups;
    std::vector<Group> m_Undone;
    Group m_Open;
};

} // namespace Nib

#endif
