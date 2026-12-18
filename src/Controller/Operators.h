#ifndef OPERATORS_H
#define OPERATORS_H

#include "Model/Document.h"
#include "Model/Editor.h"
#include "Model/Position.h"
#include "Model/Region.h"

#include <functional>
#include <string>
#include <string_view>

namespace Nib {

class Operator {
public:
    void Apply(Editor &editor, const Region &region);
    bool IsRepeatable() const;

    virtual ~Operator() = default;

protected:
    static void EraseIntoRegister(Editor &editor, Position from, Position to);
    static void SplitEdgeTabs(Document &document, const Region &region);
    static std::string EraseBlock(Document &document, const Region &region);
    static void MoveToStart(Editor &editor, const Region &region);

private:
    virtual void DoApply(Editor &editor, const Region &region) = 0;
    virtual bool DoIsRepeatable() const;
};

class DeleteOperator : public Operator {
private:
    void DoApply(Editor &editor, const Region &region) override;
};

class YankOperator : public Operator {
private:
    void DoApply(Editor &editor, const Region &region) override;
    bool DoIsRepeatable() const override;

    static std::string CopyBlock(const Buffer &buffer, const Region &region);
};

class ChangeOperator : public Operator {
private:
    void DoApply(Editor &editor, const Region &region) override;
};

class MapOperator : public Operator {
public:
    explicit MapOperator(std::function<char32_t(char32_t)> map);

    static char32_t ToggleCase(char32_t c);
    static char32_t MakeLower(char32_t c);
    static char32_t MakeUpper(char32_t c);

private:
    void DoApply(Editor &editor, const Region &region) override;
    std::string MapText(std::string_view text) const;

    std::function<char32_t(char32_t)> m_Map;
};

class PutOperator : public Operator {
public:
    explicit PutOperator(bool keepRegister);

private:
    void DoApply(Editor &editor, const Region &region) override;
    void PutOverBlock(Editor &editor, const Region &region, const std::string &text, RegionKind kind) const;

    bool m_KeepRegister;
};

class JoinOperator : public Operator {
private:
    void DoApply(Editor &editor, const Region &region) override;
};

class BlockInsertOperator : public Operator {
public:
    explicit BlockInsertOperator(bool append);

private:
    void DoApply(Editor &editor, const Region &region) override;

    bool m_Append;
};

} // namespace Nib

#endif
