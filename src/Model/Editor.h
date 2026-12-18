#ifndef EDITOR_H
#define EDITOR_H

#include "Model/CommandLine.h"
#include "Model/Document.h"
#include "Model/LastSearch.h"
#include "Model/Observer.h"
#include "Model/Registers.h"
#include "Model/Session.h"
#include "Model/StatusLine.h"

#include <cstddef>
#include <string>

namespace Nib {

enum class EditMode { k_Normal, k_Insert, k_Replace, k_CommandLine };

class Editor : public Subject {
public:
    explicit Editor(std::string filename);

    Document &GetDocument();
    const Document &GetDocument() const;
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
    bool IsQuitting() const;

    void EnterInsert(size_t count);
    void OpenLineBelow(size_t count);
    void OpenLineAbove(size_t count);
    void EnterReplace(size_t count);
    void EnterNormal();
    void EnterCommandLine(char prefix);
    std::string LeaveCommandLine();
    void Quit();

    void ReportFailure();
    bool HasFailed() const;
    bool TakeFailure();

private:
    void StartInsert(size_t count, bool opensLine);

    Document m_Document;
    InsertSession m_Insert;
    ReplaceSession m_Replace;
    CommandLine m_CommandLine;
    StatusLine m_Status;
    Registers m_Registers;
    LastSearch m_Search;
    EditMode m_Mode = EditMode::k_Normal;
    bool m_Quit = false;
    bool m_Failed = false;
};

} // namespace Nib

#endif
