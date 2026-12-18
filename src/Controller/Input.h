#ifndef INPUT_H
#define INPUT_H

#include "Model/Keys.h"

namespace Nib {

class InputSource {
public:
    Key ReadKey();

    virtual ~InputSource() = default;

private:
    virtual Key DoReadKey() = 0;
};

} // namespace Nib

#endif
