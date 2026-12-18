#ifndef LAST_SEARCH_H
#define LAST_SEARCH_H

#include <string>

namespace Nib {

class LastSearch {
public:
    void Set(std::string pattern, bool forward);

    const std::string &GetPattern() const
    {
        return m_Pattern;
    }

    bool IsForward() const
    {
        return m_Forward;
    }

    bool IsHighlighted() const
    {
        return m_Highlighted;
    }

    void ShowHighlight()
    {
        m_Highlighted = true;
    }

    void HideHighlight()
    {
        m_Highlighted = false;
    }

private:
    std::string m_Pattern;
    bool m_Forward = true;
    bool m_Highlighted = false;
};

} // namespace Nib

#endif
