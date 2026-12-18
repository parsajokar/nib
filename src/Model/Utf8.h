#ifndef UTF8_H
#define UTF8_H

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace Nib {

class Utf8 {
public:
    static constexpr size_t k_TabStop = 4;

    static size_t GetCharLength(std::string_view s, size_t i);
    static size_t FindNextChar(std::string_view s, size_t i);
    static size_t FindPrevChar(std::string_view s, size_t i);
    static size_t CountChars(std::string_view s, size_t from, size_t to);
    static std::optional<char32_t> DecodeChar(std::string_view s, size_t i);
    static std::string EncodeChar(char32_t c);

    static bool IsPrintable(std::string_view s, size_t i);
    static size_t GetCharWidth(std::string_view s, size_t i);
    static size_t ComputeWidth(std::string_view s);
    static size_t ComputeColumns(std::string_view line, size_t bytes);
    static size_t FindColAtColumn(std::string_view line, size_t column);
    static size_t FindByteAtColumn(std::string_view line, size_t column);
    static std::string SplitTabAt(std::string_view line, size_t column);

private:
    static bool IsContinuation(char c);
    static size_t GetExpectedLength(unsigned char lead);
    static size_t AdvanceColumn(std::string_view line, size_t i, size_t column);
};

} // namespace Nib

#endif
