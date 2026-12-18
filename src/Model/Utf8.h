#ifndef UTF8_H
#define UTF8_H

#include <cstddef>
#include <string>

namespace Nib {

class Utf8 {
public:
    static constexpr size_t k_TabStop = 4;
    static constexpr char32_t k_Invalid = 0xFFFFFFFF;

    static size_t GetCharLength(const std::string &s, size_t i);
    static size_t FindNextChar(const std::string &s, size_t i);
    static size_t FindPrevChar(const std::string &s, size_t i);
    static size_t CountChars(const std::string &s, size_t from, size_t to);
    static char32_t DecodeChar(const std::string &s, size_t i);
    static std::string EncodeChar(char32_t c);

    static bool IsPrintable(const std::string &s, size_t i);
    static size_t GetCharWidth(const std::string &s, size_t i);
    static size_t ComputeWidth(const std::string &s);
    static size_t ComputeColumns(const std::string &line, size_t bytes);
    static size_t FindColAtColumn(const std::string &line, size_t column);
    static size_t FindByteAtColumn(const std::string &line, size_t column);
    static std::string SplitTabAt(const std::string &line, size_t column);

private:
    static bool IsContinuation(char c);
    static size_t GetExpectedLength(unsigned char lead);
    static size_t AdvanceColumn(const std::string &line, size_t i, size_t column);
};

} // namespace Nib

#endif
