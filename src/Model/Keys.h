#ifndef KEYS_H
#define KEYS_H

namespace Nib {

using Key = int;

namespace Keys {

constexpr Key k_None = -1;
constexpr Key k_Enter = '\n';
constexpr Key k_Escape = 27;
constexpr Key k_Backspace = 127;
constexpr Key k_CtrlB = 2;
constexpr Key k_CtrlD = 4;
constexpr Key k_CtrlF = 6;
constexpr Key k_CtrlG = 7;
constexpr Key k_CtrlN = 14;
constexpr Key k_CtrlP = 16;
constexpr Key k_CtrlR = 18;
constexpr Key k_CtrlS = 19;
constexpr Key k_CtrlU = 21;
constexpr Key k_CtrlV = 22;
constexpr Key k_CtrlW = 23;
constexpr Key k_Resize = 0x110000;

bool IsPrintable(Key k);

bool IsDigit(Key k);

} // namespace Keys

} // namespace Nib

#endif
