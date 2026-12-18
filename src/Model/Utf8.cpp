#include "Model/Utf8.h"

#include <algorithm>
#include <wchar.h>

namespace Nib {

size_t Utf8::GetCharLength(std::string_view s, size_t i)
{
    if (i >= s.size()) {
        return 0;
    }

    unsigned char lead = static_cast<unsigned char>(s[i]);
    size_t length = GetExpectedLength(lead);
    if (length == 1 || i + length > s.size()) {
        return 1;
    }

    for (size_t k = 1; k < length; ++k) {
        if (!IsContinuation(s[i + k])) {
            return 1;
        }
    }

    unsigned char second = static_cast<unsigned char>(s[i + 1]);
    bool overlong = (lead == 0xE0 && second < 0xA0) || (lead == 0xF0 && second < 0x90);
    bool outOfRange = (lead == 0xED && second > 0x9F) || (lead == 0xF4 && second > 0x8F);
    if (overlong || outOfRange) {
        return 1;
    }

    return length;
}

size_t Utf8::FindNextChar(std::string_view s, size_t i)
{
    return std::min(i + std::max<size_t>(GetCharLength(s, i), 1), s.size());
}

size_t Utf8::FindPrevChar(std::string_view s, size_t i)
{
    if (i == 0) {
        return 0;
    }

    size_t j = i - 1;
    while (j > 0 && i - j < 4 && IsContinuation(s[j])) {
        --j;
    }

    return GetCharLength(s, j) == i - j ? j : i - 1;
}

size_t Utf8::CountChars(std::string_view s, size_t from, size_t to)
{
    size_t count = 0;
    for (size_t i = from; i < to; i = FindNextChar(s, i)) {
        ++count;
    }

    return count;
}

std::optional<char32_t> Utf8::DecodeChar(std::string_view s, size_t i)
{
    size_t length = GetCharLength(s, i);
    if (length == 0) {
        return std::nullopt;
    }

    unsigned char lead = static_cast<unsigned char>(s[i]);
    if (length == 1 && lead >= 0x80) {
        return std::nullopt;
    }

    if (length == 1) {
        return lead;
    }

    char32_t c = lead & (0x7F >> length);
    for (size_t k = 1; k < length; ++k) {
        c = (c << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
    }

    return c;
}

std::string Utf8::EncodeChar(char32_t c)
{
    std::string out;
    if (c < 0x80) {
        out += static_cast<char>(c);
    } else if (c < 0x800) {
        out += static_cast<char>(0xC0 | (c >> 6));
        out += static_cast<char>(0x80 | (c & 0x3F));
    } else if (c < 0x10000) {
        out += static_cast<char>(0xE0 | (c >> 12));
        out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (c & 0x3F));
    } else if (c <= 0x10FFFF) {
        out += static_cast<char>(0xF0 | (c >> 18));
        out += static_cast<char>(0x80 | ((c >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (c & 0x3F));
    }

    return out;
}

bool Utf8::IsPrintable(std::string_view s, size_t i)
{
    std::optional<char32_t> c = DecodeChar(s, i);
    if (!c || *c < 0x20 || *c == 0x7F) {
        return false;
    }

    return wcwidth(static_cast<wchar_t>(*c)) >= 0;
}

size_t Utf8::GetCharWidth(std::string_view s, size_t i)
{
    if (!IsPrintable(s, i)) {
        return 1;
    }

    return static_cast<size_t>(wcwidth(static_cast<wchar_t>(*DecodeChar(s, i))));
}

size_t Utf8::ComputeWidth(std::string_view s)
{
    size_t width = 0;
    for (size_t i = 0; i < s.size(); i = FindNextChar(s, i)) {
        width += GetCharWidth(s, i);
    }

    return width;
}

size_t Utf8::ComputeColumns(std::string_view line, size_t bytes)
{
    size_t column = 0;
    for (size_t i = 0; i < bytes && i < line.size(); i = FindNextChar(line, i)) {
        column = AdvanceColumn(line, i, column);
    }

    return column;
}

size_t Utf8::FindColAtColumn(std::string_view line, size_t column)
{
    size_t current = 0;
    for (size_t i = 0; i < line.size(); i = FindNextChar(line, i)) {
        size_t next = AdvanceColumn(line, i, current);
        if (next > column) {
            return i;
        }

        current = next;
    }

    return line.size();
}

size_t Utf8::FindByteAtColumn(std::string_view line, size_t column)
{
    size_t current = 0;
    for (size_t i = 0; i < line.size(); i = FindNextChar(line, i)) {
        if (current >= column) {
            return i;
        }

        current = AdvanceColumn(line, i, current);
    }

    return line.size();
}

std::string Utf8::SplitTabAt(std::string_view line, size_t column)
{
    size_t current = 0;
    for (size_t i = 0; i < line.size() && current < column; i = FindNextChar(line, i)) {
        size_t next = AdvanceColumn(line, i, current);
        if (line[i] == '\t' && column < next) {
            std::string split{line.substr(0, i)};
            split.append(next - current, ' ');
            split.append(line.substr(i + 1));

            return split;
        }

        current = next;
    }

    return std::string{line};
}

bool Utf8::IsContinuation(char c)
{
    return (static_cast<unsigned char>(c) & 0xC0) == 0x80;
}

size_t Utf8::GetExpectedLength(unsigned char lead)
{
    if (lead >= 0xC2 && lead <= 0xDF) {
        return 2;
    }

    if (lead >= 0xE0 && lead <= 0xEF) {
        return 3;
    }

    if (lead >= 0xF0 && lead <= 0xF4) {
        return 4;
    }

    return 1;
}

size_t Utf8::AdvanceColumn(std::string_view line, size_t i, size_t column)
{
    if (line[i] == '\t') {
        return (column / k_TabStop + 1) * k_TabStop;
    }

    return column + GetCharWidth(line, i);
}

} // namespace Nib
