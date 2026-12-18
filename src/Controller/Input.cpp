#include "Controller/Input.h"

namespace Nib {

Key InputSource::ReadKey()
{
    return DoReadKey();
}

} // namespace Nib
