#include "Controller/Operators.h"
#include "Controller/Command.h"
#include "Controller/Motion.h"
#include "Model/Buffer.h"
#include "Model/Registers.h"
#include "Model/StatusLine.h"
#include "Model/Utf8.h"

#include <cwctype>
#include <optional>
#include <utility>

namespace Nib {

void Operator::Apply(Editor &editor, const Region &region)
{
    DoApply(editor, region);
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
        editor.GetRegisters().Store(text, RegionKind::k_Charwise);
    }
}

void Operator::SplitEdgeTabs(Document &document, const Region &region)
{
    if (region.kind != RegionKind::k_Block) {
        return;
    }

    for (size_t row = region.from.row; row <= region.to.row; ++row) {
        document.SplitTabAt(row, region.left);
        if (!region.toLineEnd) {
            document.SplitTabAt(row, region.right);
        }
    }
}

std::string Operator::EraseBlock(Document &document, const Region &region)
{
    std::string text;
    for (size_t row = region.from.row; row <= region.to.row; ++row) {
        std::pair<size_t, size_t> bytes = region.FindRowBytes(row, document.GetBuffer().GetLine(row));
        if (bytes.first < bytes.second) {
            text += document.EraseText({row, bytes.first}, {row, bytes.second});
        }

        if (row < region.to.row) {
            text += "\n";
        }
    }

    return text;
}

void Operator::MoveToStart(Editor &editor, const Region &region)
{
    Document &document = editor.GetDocument();
    size_t row = region.from.row;
    size_t col = region.FindRowBytes(row, document.GetBuffer().GetLine(row)).first;
    document.MoveCursor({row, col}, col);
}

void DeleteOperator::DoApply(Editor &editor, const Region &region)
{
    Document &document = editor.GetDocument();
    switch (region.kind) {
    case RegionKind::k_Charwise:
        EraseIntoRegister(editor, region.from, region.to);
        break;

    case RegionKind::k_Linewise:
        editor.GetRegisters().Store(document.EraseLines(region.from.row, region.to.row), RegionKind::k_Linewise);
        FirstNonBlankMotion{}.MoveCursor(editor, 1);
        break;

    case RegionKind::k_Block:
        SplitEdgeTabs(document, region);
        editor.GetRegisters().Store(EraseBlock(document, region), RegionKind::k_Block);
        MoveToStart(editor, region);
        break;
    }
}

void YankOperator::DoApply(Editor &editor, const Region &region)
{
    Document &document = editor.GetDocument();
    const Buffer &buffer = document.GetBuffer();
    Registers &registers = editor.GetRegisters();
    switch (region.kind) {
    case RegionKind::k_Charwise:
        if (region.from != region.to) {
            registers.Store(buffer.GetText(region.from, region.to), RegionKind::k_Charwise);
        }

        document.MoveCursor(region.from, region.from.col);
        break;

    case RegionKind::k_Linewise:
        registers.Store(buffer.GetText({region.from.row, 0}, buffer.GetLineEnd(region.to.row)) + "\n", RegionKind::k_Linewise);
        document.MoveCursor(region.from, region.from.col);
        break;

    case RegionKind::k_Block:
        registers.Store(CopyBlock(buffer, region), RegionKind::k_Block);
        MoveToStart(editor, region);
        break;
    }
}

bool YankOperator::DoIsRepeatable() const
{
    return false;
}

std::string YankOperator::CopyBlock(const Buffer &buffer, const Region &region)
{
    std::string text;
    for (size_t row = region.from.row; row <= region.to.row; ++row) {
        std::string line = Utf8::SplitTabAt(buffer.GetLine(row), region.left);
        if (!region.toLineEnd) {
            line = Utf8::SplitTabAt(line, region.right);
        }

        std::pair<size_t, size_t> bytes = region.FindRowBytes(row, line);
        text += line.substr(bytes.first, bytes.second - bytes.first);
        if (row < region.to.row) {
            text += "\n";
        }
    }

    return text;
}

void ChangeOperator::DoApply(Editor &editor, const Region &region)
{
    Document &document = editor.GetDocument();
    switch (region.kind) {
    case RegionKind::k_Charwise:
        editor.EnterInsert(1);
        EraseIntoRegister(editor, region.from, region.to);
        break;

    case RegionKind::k_Linewise:
        editor.EnterInsert(1);
        editor.GetRegisters().Store(document.EraseText({region.from.row, 0}, document.GetBuffer().GetLineEnd(region.to.row)) + "\n", RegionKind::k_Linewise);
        break;

    case RegionKind::k_Block:
        SplitEdgeTabs(document, region);
        editor.GetRegisters().Store(EraseBlock(document, region), RegionKind::k_Block);
        editor.EnterBlockInsert(region, false);
        break;
    }
}

MapOperator::MapOperator(std::function<char32_t(char32_t)> map):
    m_Map{std::move(map)}
{
}

char32_t MapOperator::ToggleCase(char32_t c)
{
    wint_t w = static_cast<wint_t>(c);

    return static_cast<char32_t>(std::iswupper(w) ? std::towlower(w) : std::towupper(w));
}

char32_t MapOperator::MakeLower(char32_t c)
{
    return static_cast<char32_t>(std::towlower(static_cast<wint_t>(c)));
}

char32_t MapOperator::MakeUpper(char32_t c)
{
    return static_cast<char32_t>(std::towupper(static_cast<wint_t>(c)));
}

void MapOperator::DoApply(Editor &editor, const Region &region)
{
    Document &document = editor.GetDocument();
    SplitEdgeTabs(document, region);
    for (size_t row = region.from.row; row <= region.GetLastRow(); ++row) {
        const std::string &line = document.GetBuffer().GetLine(row);
        std::pair<size_t, size_t> bytes = region.FindRowBytes(row, line);
        if (bytes.first == bytes.second) {
            continue;
        }

        std::string mapped = MapText(std::string_view{line}.substr(bytes.first, bytes.second - bytes.first));
        document.EraseText({row, bytes.first}, {row, bytes.second});
        document.InsertText({row, bytes.first}, mapped);
    }

    MoveToStart(editor, region);
}

std::string MapOperator::MapText(std::string_view text) const
{
    std::string mapped;
    for (size_t i = 0; i < text.size(); i = Utf8::FindNextChar(text, i)) {
        std::optional<char32_t> c = Utf8::DecodeChar(text, i);
        if (c) {
            mapped += Utf8::EncodeChar(m_Map(*c));
        } else {
            mapped += text.substr(i, Utf8::FindNextChar(text, i) - i);
        }
    }

    return mapped;
}

PutOperator::PutOperator(bool keepRegister):
    m_KeepRegister{keepRegister}
{
}

void PutOperator::DoApply(Editor &editor, const Region &region)
{
    Registers &registers = editor.GetRegisters();
    if (registers.GetText().empty()) {
        editor.GetStatusLine().ShowMessage("Nothing in register");
        editor.ReportFailure();
        return;
    }

    std::string text = registers.GetText();
    RegionKind kind = registers.GetKind();
    if (region.kind == RegionKind::k_Block) {
        PutOverBlock(editor, region, text, kind);
        return;
    }

    Document &document = editor.GetDocument();
    bool linewise = region.kind == RegionKind::k_Linewise;
    Position from = linewise ? Position{region.from.row, 0} : region.from;
    Position to = linewise ? document.GetBuffer().GetLineEnd(region.to.row) : region.to;
    std::string erased = document.EraseText(from, to);
    if (!m_KeepRegister) {
        registers.Store(linewise ? erased + "\n" : erased, region.kind);
    }

    if (kind == RegionKind::k_Block) {
        document.InsertBlock(from.row, Utf8::ComputeColumns(document.GetBuffer().GetLine(from.row), from.col), text);
        document.MoveCursor(from, from.col);
        return;
    }

    bool linewiseText = kind == RegionKind::k_Linewise;
    if (linewiseText && linewise) {
        text.pop_back();
    } else if (linewiseText) {
        text.insert(0, "\n");
    }

    Position end = document.InsertText(from, text);
    if (linewiseText) {
        size_t row = linewise ? from.row : from.row + 1;
        document.MoveCursor({row, 0}, 0);
        FirstNonBlankMotion{}.MoveCursor(editor, 1);
        return;
    }

    size_t col = Utf8::FindPrevChar(document.GetBuffer().GetLine(end.row), end.col);
    document.MoveCursor({end.row, col}, col);
}

void PutOperator::PutOverBlock(Editor &editor, const Region &region, const std::string &text, RegionKind kind) const
{
    Document &document = editor.GetDocument();
    SplitEdgeTabs(document, region);
    std::string erased = EraseBlock(document, region);
    if (!m_KeepRegister) {
        editor.GetRegisters().Store(erased, RegionKind::k_Block);
    }

    size_t row = region.from.row;
    size_t col = region.FindRowBytes(row, document.GetBuffer().GetLine(row)).first;
    if (kind == RegionKind::k_Block) {
        document.InsertBlock(row, region.left, text);
    } else if (kind == RegionKind::k_Linewise) {
        document.InsertLines(region.to.row + 1, text);
    } else if (text.find('\n') == std::string::npos) {
        for (size_t r = row; r <= region.to.row; ++r) {
            document.InsertAtColumn(r, region.left, text, false);
        }
    } else {
        document.InsertText({row, col}, text);
    }

    document.MoveCursor({row, col}, col);
}

void JoinOperator::DoApply(Editor &editor, const Region &region)
{
    editor.GetDocument().MoveCursor({region.from.row, 0}, 0);
    JoinCommand{}.Execute(editor, region.GetLastRow() - region.from.row + 1);
}

BlockInsertOperator::BlockInsertOperator(bool append):
    m_Append{append}
{
}

void BlockInsertOperator::DoApply(Editor &editor, const Region &region)
{
    editor.EnterBlockInsert(region, m_Append);
}

} // namespace Nib
