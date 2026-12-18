#include "Model/DocumentManager.h"

#include <algorithm>

namespace Nib {

DocumentManager::DocumentManager(Subject &subject, StatusLine &status, const std::vector<std::filesystem::path> &filenames):
    m_Subject{subject},
    m_Status{status}
{
    for (const std::filesystem::path &filename : filenames) {
        Open(filename);
    }

    if (m_Documents.empty()) {
        AddUnnamed();
    }

    m_Current = 0;
}

Document &DocumentManager::GetCurrent()
{
    return *m_Documents[m_Current];
}

const Document &DocumentManager::GetCurrent() const
{
    return *m_Documents[m_Current];
}

const Document &DocumentManager::GetAt(size_t index) const
{
    return *m_Documents[index];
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

bool DocumentManager::Open(const std::filesystem::path &filename)
{
    size_t index = Find(filename);
    if (index == m_Documents.size()) {
        if (!Document::IsFileReadable(filename)) {
            m_Status.ShowMessage("Do not have permission to open the file");
            return false;
        }

        m_Documents.push_back(std::make_unique<Document>(m_Subject, m_NextId++, filename));
    }

    m_Current = index;

    return true;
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

size_t DocumentManager::Find(const std::filesystem::path &filename) const
{
    for (size_t i = 0; i < m_Documents.size(); ++i) {
        if (m_Documents[i]->IsSameFile(filename)) {
            return i;
        }
    }

    return m_Documents.size();
}

void DocumentManager::AddUnnamed()
{
    m_Documents.push_back(std::make_unique<Document>(m_Subject, m_NextId++, std::filesystem::path{}));
}

} // namespace Nib
