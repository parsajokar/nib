#ifndef EDITOR_H
#define EDITOR_H

#include "Model/CommandLine.h"
#include "Model/Document.h"
#include "Model/DocumentManager.h"
#include "Model/LastSearch.h"
#include "Model/Observer.h"
#include "Model/Position.h"
#include "Model/Region.h"
#include "Model/Registers.h"
#include "Model/Session.h"
#include "Model/StatusLine.h"

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Nib {

enum class EditMode {
    k_Normal,
    k_Insert,
    k_Replace,
    k_CommandLine,
    k_Visual,
    k_VisualLine,
    k_VisualBlock
};

class Editor : public Subject {
public:
    explicit Editor(const std::vector<std::filesystem::path> &filenames);

    Document &GetDocument()
    {
        return m_Documents.GetCurrent();
    }

    const Document &GetDocument() const
    {
        return m_Documents.GetCurrent();
    }

    const DocumentManager &GetDocuments() const
    {
        return m_Documents;
    }

    const Document *FindUnsavedDocument() const
    {
        return m_Documents.FindUnsaved();
    }

    InsertSession &GetInsertSession()
    {
        return m_Insert;
    }

    ReplaceSession &GetReplaceSession()
    {
        return m_Replace;
    }

    CommandLine &GetCommandLine()
    {
        return m_CommandLine;
    }

    const CommandLine &GetCommandLine() const
    {
        return m_CommandLine;
    }

    StatusLine &GetStatusLine()
    {
        return m_Status;
    }

    const StatusLine &GetStatusLine() const
    {
        return m_Status;
    }

    Registers &GetRegisters()
    {
        return m_Registers;
    }

    LastSearch &GetLastSearch()
    {
        return m_Search;
    }

    const LastSearch &GetLastSearch() const
    {
        return m_Search;
    }

    EditMode GetMode() const
    {
        return m_Mode;
    }

    bool IsVisual() const
    {
        return m_Mode == EditMode::k_Visual || m_Mode == EditMode::k_VisualLine || m_Mode == EditMode::k_VisualBlock;
    }

    Region GetRegion() const;

    bool IsQuitting() const
    {
        return m_Quit;
    }

    bool IsPicking() const
    {
        return m_Picking;
    }

    void EnterInsert(size_t count);
    void EnterBlockInsert(const Region &region, bool append);
    void OpenLineBelow(size_t count);
    void OpenLineAbove(size_t count);
    void EnterReplace(size_t count);
    void EnterNormal();
    void EnterVisual(EditMode mode);
    void SwapVisualEnds();
    void SwapBlockSides();
    void ReselectVisual();
    void EnterCommandLine(char prefix);
    std::string LeaveCommandLine();

    void Quit()
    {
        m_Quit = true;
    }

    bool OpenDocument(const std::filesystem::path &filename);
    void SwitchToNextDocument(size_t count);
    void SwitchToPreviousDocument(size_t count);
    void CloseDocument();

    void CancelClose()
    {
        m_ClosePending = false;
    }

    void ToggleSplitView();
    void MergeWithTab(size_t number);
    void CancelPicking();

    void ReportFailure()
    {
        m_Failed = true;
    }

    bool HasFailed() const
    {
        return m_Failed;
    }

    bool TakeFailure();

private:
    struct LastVisual {
        Position anchor;
        Position cursor;
        EditMode mode;
    };

    void StartInsert(size_t count, bool opensLine);
    Position ClampToBuffer(Position p) const;

    static std::pair<size_t, size_t> FindCharColumns(std::string_view line, size_t col);
    void ShowDocumentInfo();

    StatusLine m_Status;
    DocumentManager m_Documents;
    InsertSession m_Insert;
    ReplaceSession m_Replace;
    CommandLine m_CommandLine;
    Registers m_Registers;
    LastSearch m_Search;
    EditMode m_Mode = EditMode::k_Normal;
    Position m_VisualAnchor;
    std::map<size_t, LastVisual> m_LastVisuals;
    bool m_Quit = false;
    bool m_Failed = false;
    bool m_ClosePending = false;
    bool m_Picking = false;
};

} // namespace Nib

#endif
