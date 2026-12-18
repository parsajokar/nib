#include "Controller/Operators.h"
#include "Controller/Motion.h"
#include "Model/Buffer.h"
#include "Model/Document.h"

#include <string>

namespace Nib {

void Operator::Apply(Editor &editor, Position from, Position to, bool linewise)
{
    DoApply(editor, from, to, linewise);
}

bool Operator::IsRepeatable() const
{
    return DoIsRepeatable();
}

bool Operator::DoIsRepeatable() const
{
    return true;
}

void Operator::EraseIntoRegister(Editor &editor, Position from, Position to)
{
    std::string text = editor.GetDocument().EraseText(from, to);
    if (!text.empty()) {
        editor.GetRegisters().Store(text, false);
    }
}

void DeleteOperator::DoApply(Editor &editor, Position from, Position to, bool linewise)
{
    if (linewise) {
        editor.GetRegisters().Store(editor.GetDocument().EraseLines(from.row, to.row), true);
        FirstNonBlankMotion{}.MoveCursor(editor, 1);
        return;
    }

    EraseIntoRegister(editor, from, to);
}

void YankOperator::DoApply(Editor &editor, Position from, Position to, bool linewise)
{
    Document &document = editor.GetDocument();
    const Buffer &buffer = document.GetBuffer();
    if (linewise) {
        editor.GetRegisters().Store(buffer.GetText({from.row, 0}, buffer.GetLineEnd(to.row)) + "\n", true);
    } else if (from != to) {
        editor.GetRegisters().Store(buffer.GetText(from, to), false);
    }

    document.MoveCursor(from, from.col);
}

bool YankOperator::DoIsRepeatable() const
{
    return false;
}

void ChangeOperator::DoApply(Editor &editor, Position from, Position to, bool linewise)
{
    Document &document = editor.GetDocument();
    editor.EnterInsert(1);
    if (linewise) {
        Position end = document.GetBuffer().GetLineEnd(to.row);
        editor.GetRegisters().Store(document.EraseText({from.row, 0}, end) + "\n", true);
        return;
    }

    EraseIntoRegister(editor, from, to);
}

} // namespace Nib
