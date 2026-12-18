#ifndef OPERATORS_H
#define OPERATORS_H

#include "Model/Editor.h"
#include "Model/Position.h"

namespace Nib {

class Operator {
public:
    void Apply(Editor &editor, Position from, Position to, bool linewise);
    bool IsRepeatable() const;

    virtual ~Operator() = default;

protected:
    static void EraseIntoRegister(Editor &editor, Position from, Position to);

private:
    virtual void DoApply(Editor &editor, Position from, Position to, bool linewise) = 0;
    virtual bool DoIsRepeatable() const;
};

class DeleteOperator : public Operator {
private:
    void DoApply(Editor &editor, Position from, Position to, bool linewise) override;
};

class YankOperator : public Operator {
private:
    void DoApply(Editor &editor, Position from, Position to, bool linewise) override;
    bool DoIsRepeatable() const override;
};

class ChangeOperator : public Operator {
private:
    void DoApply(Editor &editor, Position from, Position to, bool linewise) override;
};

} // namespace Nib

#endif
