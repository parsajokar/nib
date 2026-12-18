#ifndef BUFFER_H
#define BUFFER_H

#include "Model/Position.h"

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace Nib {

class Buffer {
public:
    Buffer();

    bool Load(const std::filesystem::path &path);
    bool Save(const std::filesystem::path &path);

    size_t GetLineCount() const
    {
        return m_Lines.size();
    }

    const std::string &GetLine(size_t row) const
    {
        return m_Lines.at(row);
    }

    Position GetLineEnd(size_t row) const
    {
        return {row, m_Lines.at(row).size()};
    }

    size_t GetLastCol(size_t row) const;
    size_t GetFirstNonBlank(size_t row) const;
    std::string GetIndent(size_t row) const;
    std::string GetText(Position from, Position to) const;

    bool IsModified() const
    {
        return m_Modified;
    }

    void MarkSaved()
    {
        m_Modified = false;
    }

    Position InsertText(Position at, const std::string &text);
    std::string EraseText(Position from, Position to);

private:
    std::vector<std::string> m_Lines;
    bool m_Modified = false;
};

} // namespace Nib

#endif
