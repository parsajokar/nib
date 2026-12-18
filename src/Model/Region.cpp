#include "Model/Region.h"
#include "Model/Utf8.h"

#include <algorithm>

namespace Nib {

size_t Region::GetLastRow() const
{
    if (kind == RegionKind::k_Charwise && to.col == 0 && to.row > from.row) {
        return to.row - 1;
    }

    return to.row;
}

std::pair<size_t, size_t> Region::FindRowBytes(size_t row, std::string_view line) const
{
    switch (kind) {
    case RegionKind::k_Charwise:
        return {row == from.row ? from.col : 0, row == to.row ? to.col : line.size()};

    case RegionKind::k_Linewise:
        return {0, line.size()};

    case RegionKind::k_Block:
        break;
    }

    size_t start = Utf8::FindByteAtColumn(line, left);
    size_t end = toLineEnd ? line.size() : Utf8::FindByteAtColumn(line, right);

    return {start, std::max(start, end)};
}

Region Region::ExpandToLines() const
{
    return {RegionKind::k_Linewise, {from.row, 0}, {GetLastRow(), 0}};
}

Region Region::ExtendToLineEnd() const
{
    if (kind != RegionKind::k_Block) {
        return ExpandToLines();
    }

    Region region = *this;
    region.toLineEnd = true;

    return region;
}

} // namespace Nib
