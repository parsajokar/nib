#ifndef SESSION_H
#define SESSION_H

#include "Model/Document.h"

#include <cstddef>
#include <string>
#include <vector>

namespace Nib {

class InsertSession {
public:
    explicit InsertSession(Document &document);

    void Start(size_t count, bool opensLine);
    void Type(char c);
    void EraseBackward();
    void Finish();

private:
    Document &m_Document;
    std::string m_Typed;
    size_t m_Count = 1;
    bool m_OpensLine = false;
};

class ReplaceSession {
public:
    explicit ReplaceSession(Document &document);

    void Start(size_t count);
    void Type(char c);
    void EraseBackward();
    void Finish();

private:
    struct ReplacedChar {
        char typed;
        std::string original;
    };

    Document &m_Document;
    std::vector<ReplacedChar> m_Replaced;
    size_t m_Count = 1;
};

} // namespace Nib

#endif
