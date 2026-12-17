# Python Bindings

The `kinoko` Python package allows a user to use Kinoko from Python. For now, it exposes Kinoko's courses, characters, vehicles and weight classes. It's built from source with GCC on every platform.

## Requirements

- g++ 13.1 (C++23)
- ninja 1.3
- CMake 3.15 or newer, and Ninja
- Python 3.10 or newer, with its development headers

### Linux

Install the dependencies as follows:

```bash
sudo apt install g++ cmake ninja-build python3-dev
```

Check `g++ --version`. If it's older than 13.1, install a newer GCC and point `CXX` at it when configuring.

### macOS

macOS's `g++` is Apple clang, which Kinoko doesn't support. Install GCC with Homebrew:

```bash
brew install gcc cmake ninja
```

Then point `CXX` at the install GCC version.

### Windows

Use [MSYS2](https://www.msys2.org/). In the **MINGW64** shell:

```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja mingw-w64-x86_64-python
```

Note that the Kinoko package will only work with MSYS2's Python.

## Building

From the repository root:

```bash
cmake -B build/python -G Ninja -DKINOKO_BUILD_PYTHON=ON
cmake --build build/python
```

This writes the package and its type stubs to `build/python/kinoko`. To use it, put `build/python` on `PYTHONPATH`. From the repository root, you can do so as follows:

```bash
export PYTHONPATH=$PWD/build/python
```

## Usage

```python
import kinoko

print(kinoko.Course.SNES_Mario_Circuit_3.value)       # 24
print(kinoko.Character.Funky_Kong in kinoko.Character) # True
```
