#ifndef POSITION_H
#define POSITION_H

#include <compare>
#include <cstddef>

namespace Nib {

struct Position {
    size_t row = 0;
    size_t col = 0;

    std::strong_ordering operator<=>(const Position &other) const = default;
};

} // namespace Nib

#endif
