#include "Model/Keys.h"

#include <cwctype>

namespace Nib {

namespace Keys {

bool IsPrintable(Key k)
{
    if (k < ' ' || k == 0x7F || k > 0x10FFFF) {
        return false;
    }

    return std::iswprint(static_cast<wint_t>(k));
}

bool IsDigit(Key k)
{
    return k >= '0' && k <= '9';
}

} // namespace Keys

} // namespace Nib
