#include "Controller/Input.h"

namespace Nib {

std::optional<Key> InputSource::ReadKey()
{
    return DoReadKey();
}

} // namespace Nib
