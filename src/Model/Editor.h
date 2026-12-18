#ifndef EDITOR_H
#define EDITOR_H

#include "Model/CommandLine.h"
#include "Model/Document.h"
#include "Model/DocumentManager.h"
#include "Model/LastSearch.h"
#include "Model/Observer.h"
#include "Model/Position.h"
#include "Model/Registers.h"
#include "Model/Session.h"
#include "Model/StatusLine.h"

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace Nib {

enum class EditMode {
    k_Normal,
    k_Insert,
    k_Replace,
    k_CommandLine,
    k_Visual,
    k_VisualLine
};

class Editor : public Subject {
public:
    struct Selection {
        Position from;
        Position to;
        bool linewise;
    };

    explicit Editor(const std::vector<std::filesystem::path> &filenames);

    Document &GetDocument();
    const Document &GetDocument() const;
    const DocumentManager &GetDocuments() const;
    const Document *FindUnsavedDocument() const;
    InsertSession &GetInsertSession();
    ReplaceSession &GetReplaceSession();
    CommandLine &GetCommandLine();
    const CommandLine &GetCommandLine() const;
    StatusLine &GetStatusLine();
    const StatusLine &GetStatusLine() const;
    Registers &GetRegisters();
    LastSearch &GetLastSearch();
    const LastSearch &GetLastSearch() const;
    EditMode GetMode() const;
    bool IsVisual() const;
    Selection GetSelection() const;
    bool IsQuitting() const;
    bool IsPicking() const;

    void EnterInsert(size_t count);
    void OpenLineBelow(size_t count);
    void OpenLineAbove(size_t count);
    void EnterReplace(size_t count);
    void EnterNormal();
    void EnterVisual(bool linewise);
    void SwapVisualEnds();
    void ReselectVisual();
    void EnterCommandLine(char prefix);
    std::string LeaveCommandLine();
    void Quit();

    bool OpenDocument(const std::filesystem::path &filename);
    void SwitchToNextDocument(size_t count);
    void SwitchToPreviousDocument(size_t count);
    void CloseDocument();
    void CancelClose();
    void ToggleSplitView();
    void MergeWithTab(size_t number);
    void CancelPicking();

    void ReportFailure();
    bool HasFailed() const;
    bool TakeFailure();

private:
    struct LastVisual {
        Position anchor;
        Position cursor;
        bool linewise;
    };

    void StartInsert(size_t count, bool opensLine);
    Position ClampToBuffer(Position p) const;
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
