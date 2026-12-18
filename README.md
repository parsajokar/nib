# nib, vi **N**on-**I**mproved (**B**ad)

## Requirements

- C++20
- CMake 3.20
- Ninja
- ncurses

## Building

```sh
cmake -S . -B build -G "Ninja Multi-Config" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build --config RelWithDebInfo
```

## Running

```sh
nib [file ...]
```
