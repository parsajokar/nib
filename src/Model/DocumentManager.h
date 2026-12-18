#ifndef DOCUMENT_MANAGER_H
#define DOCUMENT_MANAGER_H

#include "Model/Document.h"
#include "Model/Observer.h"
#include "Model/StatusLine.h"

#include <cstddef>
#include <filesystem>
#include <memory>
#include <vector>

namespace Nib {

class DocumentManager {
public:
    DocumentManager(Subject &subject, StatusLine &status, const std::vector<std::filesystem::path> &filenames);

    Document &GetCurrent();
    const Document &GetCurrent() const;
    const Document &GetAt(size_t index) const;
    size_t GetCurrentIndex() const;
    size_t GetCount() const;
    const Document *FindUnsaved() const;

    bool Open(const std::filesystem::path &filename);
    void SwitchToNext(size_t count);
    void SwitchToPrevious(size_t count);
    void CloseCurrent();

private:
    size_t Find(const std::filesystem::path &filename) const;
    void AddUnnamed();

    Subject &m_Subject;
    StatusLine &m_Status;
    std::vector<std::unique_ptr<Document>> m_Documents;
    size_t m_Current = 0;
    size_t m_NextId = 0;
};

} // namespace Nib

#endif
