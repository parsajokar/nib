#ifndef LAST_SEARCH_H
#define LAST_SEARCH_H

#include <string>

namespace Nib {

class LastSearch {
public:
    void Set(std::string pattern, bool forward);
    const std::string &GetPattern() const;
    bool IsForward() const;
    bool IsHighlighted() const;
    void ShowHighlight();
    void HideHighlight();

private:
    std::string m_Pattern;
    bool m_Forward = true;
    bool m_Highlighted = false;
};

} // namespace Nib

#endif
