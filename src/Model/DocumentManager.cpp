#include "Model/DocumentManager.h"

#include <algorithm>

namespace Nib {

DocumentManager::DocumentManager(Subject &subject, const std::vector<std::filesystem::path> &filenames):
    m_Subject{subject}
{
    for (const std::filesystem::path &filename : filenames) {
        Add(filename);
    }

    if (m_Documents.empty()) {
        AddUnnamed();
    }
}

Document &DocumentManager::GetCurrent()
{
    return *m_Documents[m_Current];
}

const Document &DocumentManager::GetCurrent() const
{
    return *m_Documents[m_Current];
}

size_t DocumentManager::GetCurrentIndex() const
{
    return m_Current;
}

size_t DocumentManager::GetCount() const
{
    return m_Documents.size();
}

const Document *DocumentManager::FindUnsaved() const
{
    if (GetCurrent().GetBuffer().IsModified()) {
        return &GetCurrent();
    }

    for (const std::unique_ptr<Document> &document : m_Documents) {
        if (document->GetBuffer().IsModified()) {
            return document.get();
        }
    }

    return nullptr;
}

void DocumentManager::Open(const std::filesystem::path &filename)
{
    m_Current = Add(filename);
}

void DocumentManager::SwitchToNext(size_t count)
{
    m_Current = (m_Current + count) % m_Documents.size();
}

void DocumentManager::SwitchToPrevious(size_t count)
{
    size_t size = m_Documents.size();
    m_Current = (m_Current + size - count % size) % size;
}

void DocumentManager::CloseCurrent()
{
    m_Documents.erase(m_Documents.begin() + m_Current);
    if (m_Documents.empty()) {
        AddUnnamed();
    }

    m_Current = std::min(m_Current, m_Documents.size() - 1);
}

size_t DocumentManager::Add(const std::filesystem::path &filename)
{
    for (size_t i = 0; i < m_Documents.size(); ++i) {
        if (m_Documents[i]->IsSameFile(filename)) {
            return i;
        }
    }

    m_Documents.push_back(std::make_unique<Document>(m_Subject, m_NextId++, filename));

    return m_Documents.size() - 1;
}

void DocumentManager::AddUnnamed()
{
    m_Documents.push_back(std::make_unique<Document>(m_Subject, m_NextId++, std::filesystem::path{}));
}

} // namespace Nib
