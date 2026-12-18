#ifndef SESSION_H
#define SESSION_H

#include "Model/Document.h"

#include <cstddef>
#include <string>
#include <vector>

namespace Nib {

class InsertSession {
public:
    void Start(Document &document, size_t count, bool opensLine);
    const std::string &GetTyped() const;
    void Type(const std::string &text);
    void BreakLine();
    void Indent(const std::string &indent);
    void EraseBackward();
    void Finish();

private:
    void RemoveUnusedIndent();

    Document *m_Document = nullptr;
    std::string m_Typed;
    size_t m_Count = 1;
    bool m_OpensLine = false;
    size_t m_AutoIndent = 0;
};

class ReplaceSession {
public:
    void Start(Document &document, size_t count);
    void Type(const std::string &text);
    void EraseBackward();
    void Finish();

private:
    struct ReplacedChar {
        std::string typed;
        std::string original;
    };

    Document *m_Document = nullptr;
    std::vector<ReplacedChar> m_Replaced;
    size_t m_Count = 1;
};

} // namespace Nib

#endif
