#ifndef CHANGE_H
#define CHANGE_H

#include "Model/Buffer.h"
#include "Model/Position.h"

#include <string>

namespace Nib {

class Change {
public:
    void Apply(Buffer &buffer);
    void Revert(Buffer &buffer);

    virtual ~Change() = default;

private:
    virtual void DoApply(Buffer &buffer) = 0;
    virtual void DoRevert(Buffer &buffer) = 0;
};

class InsertTextChange : public Change {
public:
    InsertTextChange(Position at, std::string text);

    Position GetEnd() const
    {
        return m_End;
    }

private:
    void DoApply(Buffer &buffer) override;
    void DoRevert(Buffer &buffer) override;

    Position m_At;
    std::string m_Text;
    Position m_End;
};

class EraseTextChange : public Change {
public:
    EraseTextChange(Position from, Position to);

    const std::string &GetErased() const
    {
        return m_Erased;
    }

private:
    void DoApply(Buffer &buffer) override;
    void DoRevert(Buffer &buffer) override;

    Position m_From;
    Position m_To;
    std::string m_Erased;
};

} // namespace Nib

#endif
