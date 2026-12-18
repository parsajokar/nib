#include "Model/Keys.h"

namespace Nib {

namespace Keys {

bool IsPrintable(Key k)
{
    return k >= ' ' && k <= '~';
}

bool IsDigit(Key k)
{
    return k >= '0' && k <= '9';
}

} // namespace Keys

} // namespace Nib
