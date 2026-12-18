#ifndef DOCUMENT_MANAGER_H
#define DOCUMENT_MANAGER_H

#include "Model/Document.h"
#include "Model/Observer.h"
#include "Model/StatusLine.h"

#include <cstddef>
#include <filesystem>
#include <memory>
#include <optional>
#include <set>
#include <vector>

namespace Nib {

class DocumentManager {
public:
    DocumentManager(Subject &subject, StatusLine &status, const std::vector<std::filesystem::path> &filenames);

    Document &GetCurrent()
    {
        return *m_Documents[m_Current];
    }

    const Document &GetCurrent() const
    {
        return *m_Documents[m_Current];
    }

    const Document &GetAt(size_t index) const
    {
        return *m_Documents[index];
    }

    size_t GetCurrentIndex() const
    {
        return m_Current;
    }

    size_t GetCount() const
    {
        return m_Documents.size();
    }

    const Document *FindUnsaved() const;
    size_t FindTabStart(size_t index) const;
    bool IsJoinedWithNext(size_t index) const;
    bool IsCurrentMerged() const;
    std::vector<size_t> FindMergeTargets() const;

    bool Open(const std::filesystem::path &filename);
    void SwitchToNext(size_t count);
    void SwitchToPrevious(size_t count);
    void CloseCurrent();
    void MergeCurrentWith(size_t index);
    void UnmergeCurrent();

private:
    static constexpr size_t k_MaxMergeTargets = 10;

    std::optional<size_t> Find(const std::filesystem::path &filename) const;
    void AddUnnamed();

    Subject &m_Subject;
    StatusLine &m_Status;
    std::vector<std::unique_ptr<Document>> m_Documents;
    size_t m_Current = 0;
    size_t m_NextId = 0;
    std::set<size_t> m_Joined;
};

} // namespace Nib

#endif
