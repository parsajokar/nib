#ifndef TERMINAL_H
#define TERMINAL_H

#include "Model/Keys.h"

#include <string_view>

namespace Nib {

class Terminal {
public:
    Terminal();
    ~Terminal();
    Terminal(const Terminal &) = delete;
    Terminal &operator=(const Terminal &) = delete;

    int GetRows() const;
    int GetCols() const;

    Key ReadKey();

    void ClearScreen();
    void PutText(int row, int col, std::string_view text);
    void PlaceCursor(int row, int col);
    void Present();
};

} // namespace Nib

#endif
