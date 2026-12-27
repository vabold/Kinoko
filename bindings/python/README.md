# Python Bindings

The `kinoko` Python package allows a user to run Kinoko from Python. You can do things such as start a race, feed controller inputs frame by frame, and read the race's state (kart data, items, course info, race timer, lap progress, controller inputs, etc.). It's built from source with GCC on every platform.

## Requirements

- g++ 13.1 (C++23)
- ninja 1.3
- CMake 3.21
- Python 3.10, with its development headers
- The game files Kinoko needs (see [Extracting Files](../../README.md#extracting-files))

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

### Faster savestates

By default, each saved state's memory is made read-only, so that an attempted memory write can't corrupt it. Changing the memory protection costs time on every `save_state()`. If you save states often and want speed over safety, you can skip that step by passing in `-DKINOKO_FAST_SAVESTATE=ON`.

```bash
cmake -B build/python -G Ninja -DKINOKO_BUILD_PYTHON=ON -DKINOKO_FAST_SAVESTATE=ON
cmake --build build/python
```

## Usage

You can begin running Kinoko via the module with the following snippet:

```python
import kinoko

kinoko.host.init()
system = kinoko.KHostSystem.create_instance()
```

`host.init()` must be called in order to allocate the game's memory space and to make sure that denormalized floats behave how they would in-game.

[examples/play_ghost.py](https://github.com/vabold/Kinoko/blob/main/bindings/python/examples/play_ghost.py) replays a ghost file and checks that the race times match. It also shows how to save and load a state with `KHostSystem.save_state()` and `load_state()`, and how to restart the race with `reset()`:

```bash
python bindings/python/examples/play_ghost.py --root out samples/bc-ng-rta-2-20-001.rkg
```

`--root` is the directory containing the extracted `Race` folder from the game's files.

Game objects (singletons and everything their getters return) are only valid until `KHostSystem.reset()`, `KHostSystem.destroy_instance()` or `load_state()`, at which point they must be fetched again.
