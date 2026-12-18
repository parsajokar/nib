#ifndef INPUT_H
#define INPUT_H

#include "Model/Keys.h"

#include <optional>

namespace Nib {

class InputSource {
public:
    std::optional<Key> ReadKey();

    virtual ~InputSource() = default;

private:
    virtual std::optional<Key> DoReadKey() = 0;
};

} // namespace Nib

#endif
