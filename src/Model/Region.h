#ifndef REGION_H
#define REGION_H

#include "Model/Position.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

namespace Nib {

enum class RegionKind {
    k_Charwise,
    k_Linewise,
    k_Block
};

struct Region {
    RegionKind kind = RegionKind::k_Charwise;
    Position from;
    Position to;
    size_t left = 0;
    size_t right = 0;
    bool toLineEnd = false;

    size_t GetLastRow() const;
    std::pair<size_t, size_t> FindRowBytes(size_t row, std::string_view line) const;
    Region ExpandToLines() const;
    Region ExtendToLineEnd() const;
};

} // namespace Nib

#endif
