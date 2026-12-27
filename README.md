<div align="center">
  <h1>Kinoko</h1>
  <img src="https://github.com/vabold/Kinoko/assets/16770560/0e4ef63a-409a-40e4-8801-d30a27d7f7b5" width=100>

  A reimplementation of Mario Kart Wii's physics engine in C++.

[![Discord](https://img.shields.io/badge/Discord-grey?logo=discord&logoColor=white)](https://discord.gg/qjt66ptQde)
[![Doxygen](https://img.shields.io/badge/📖%20Docs-grey)](https://vabold.github.io/Kinoko/docs/html/index.html)
[![Build](https://img.shields.io/github/actions/workflow/status/vabold/Kinoko/build.yml?branch=main&event=push&label=Build)](https://github.com/vabold/Kinoko/actions?query=branch%3Amain+workflow%3ABuild)
[![License](https://img.shields.io/github/license/vabold/Kinoko)](LICENSE)
[![GitHub Release](https://img.shields.io/github/v/release/vabold/Kinoko?sort=date&style=flat&logo=Github&label=Release&color=green)](https://github.com/vabold/Kinoko/releases/latest)
</div>
<hr/><br/>

Kinoko is a reimplementation of Mario Kart Wii's physics engine in C++. This project is a spiritual continuation of [stblr/Hanachan](https://github.com/stblr/Hanachan). Like Hanachan, the goal of this reimplementation is to reach perfectly accurate ghost replay.

Unlike a byte-match decompilation, Kinoko does not aim to be one-to-one identical to the game's source. Instead, we take creative liberties to modernize the codebase and improve performance while still maintaining perfect accuracy (see [Optimizations.md](https://vabold.github.io/Kinoko/docs/html/perfoptimization.html)).

Kinoko's accuracy has been validated based on successful replay of all [CTGP-R](https://chadsoft.co.uk/) database ghosts as of February 2026, a total of ~1.6 million ghost files, as well as all archived Tool-Assisted Speedrun (TAS) ghosts on [mkwtas.com](https://mkwtas.com/).

## Table of Contents

- [Releases](#releases)
- [Building](#building)
- [Using Kinoko](#using-kinoko)
  - [Replay Mode](#replay-mode)
  - [Test Mode](#test-mode)
- [Integrating `libkinoko`](#integrating-libkinoko)
- [Python Bindings](#python-bindings)
- [Performance](#performance)
- [Contributing](#contributing)
- [Regarding Graphics Frontends](#regarding-graphics-frontends)
- [Resources](#resources)

## Releases

To get the latest version of the Kinoko executable, you can view the [Releases](https://github.com/vabold/Kinoko/releases/latest) page for portable Windows and Linux builds.

Since this repository does not distribute any game assets, you will still need to follow the steps outlined in [Extracting Files](#extracting-files) below.

## Building

### Dependencies

- g++ 13.1 (C++23)
- ninja 1.3
- Python 3.10
- CMake 3.21 (only required for building the library or Python bindings)
- Mario Kart Wii disc
- [Dolphin Emulator](https://dolphin-emu.org/), or another method to extract game files

### Extracting Files

Kinoko relies on files from the base game to run. Dolphin is the preferred method of extracting these files.

1. Make sure Mario Kart Wii is in the Dolphin game list. If it's not, click on Config, navigate to the Paths tab, and click "Add...". Find the folder Mario Kart Wii is in, and if needed, close out of the Config menu and click "Refresh".
2. Right click Mario Kart Wii in the game tab, and click "Properties".
3. Navigate to the "Filesystem" tab using the arrow keys in the top right of the properties window.
4. If "Data Partition (0)" is not already open, click the arrow next to the name to open it.
5. Right click on the `Race` folder, and click "Extract Files...".
6. Select the folder the Kinoko executable is placed in. For developers, this is the `out` folder if using `configure.py` or the `build` folder if you use the suggested CMake build commands below.

Kinoko looks for game files using relative paths from the current working directory. Step 6 above assumes that the CWD will be the location of the Kinoko executable. Optionally, you can change where Kinoko looks for the extracted files by setting the environment variable `KINOKO_FILESYSTEM_ROOT` to a directory of your choosing containing the `Race` folder.

### Build Targets

This repository supports building Kinoko in three different ways:

1. `kinoko` CLI executable
2. `libkinoko` library
3. `libkinoko` library with Python bindings

The `kinoko` executable can be used from the command-line to replay ghost files. `libkinoko` enables Kinoko to be used as a library for other applications. `libkinoko` with Python bindings enables users to write Python scripts which can interface with Kinoko via a `kinoko` Python module.

### Compiling

#### 1. `kinoko` Executable

There are two supported methods to building the Kinoko executable. The first is via `configure.py`, which generates a Ninja build file.

```bash
python configure.py
ninja
```

Alternatively, you can build via CMake.

```bash
cmake -B build -G Ninja
cmake --build build
```

#### 2. `libkinoko` Library

To build Kinoko as a library, use CMake as follows.

```bash
cmake -B build/lib -G Ninja
cmake --build build/lib --target libkinoko
```

By default, this will build a static archive (`libkinoko.a`). To build a shared library, you can pass in `-DBUILD_SHARED_LIBS=ON`.

To learn how to integrate `libkinoko.a` into another CMake project, see [Integrating `libkinoko`](#integrating-libkinoko) below.

#### 3. `libkinoko` with Python Bindings

See [bindings/python/README.md](bindings/python/README.md) for requirements and build instructions.

## Using Kinoko

The Kinoko executable supports two different modes. You can run `./kinoko --help` to list all modes, or `./kinoko <mode> --help` for a mode's options.

### Replay Mode

The simplest use of Kinoko is to determine whether or not a time trial ghost finishes the race with the timer matching what is present in the ghost `.rkg` file header. To replay a ghost, you can run:

```bash
./kinoko replay -g ghost.rkg
```

Kinoko returns `0` on successful playback or `1` if there was a lap/race timer mismatch or the ghost didn't finish the race after 10 in-game minutes have passed.

### Test Mode

When a ghost doesn't play back correctly, we want to capture the exact frame that a desynchronization occurs, as well as gain insight as to what variables desynced. We expose the ability to either test a single ghost or test against a collection of ghosts. Both methods require the use of `.krkg` files.

#### Creating KRKG Files

Test cases use a custom [`.krkg` file format](docs/KRKG.md), which stores relevant in-game memory values such as position, rotation, speed, lap completion, etc. to validate accuracy on every frame of a race. This file is generated using a custom version of MKW-SP.

1. Navigate to the [workflows](https://github.com/malleoz/mkw-sp/actions?query=branch%3Akrkg) page for the KRKG branch of [malleoz/mkw-sp](https://github.com/malleoz/mkw-sp).
2. Click on the latest successful workflow run.
3. Download the `mkw-sp-test` artifact at the bottom of the page.
4. Extract `boot.dol` to a folder of your choosing.
5. In Dolphin, navigate to Config > Paths and set `Default ISO` to the path of your Mario Kart Wii PAL ISO.
6. Navigate to `[DolphinDir]\User\Wii\title\00010004\524d4350\data`. Copy the ghost file that you want to generate a `.krkg` for to this folder, and rename it `test.rkg`.
7. In Dolphin, click Open and select the extracted `boot.dol`.
8. To improve performance of `.krkg` generation, no graphics will be rendered. Instead, wait until the game window automatically closes out once the race has finished.
9. Navigate to `[DolphinDir]\User\Wii\title\00010004\524d4350\data`. You should see a new file called `test.krkg`.

#### Single Ghost Analysis

To compare a single ghost against its expected in-game behavior, you can run the following command using the `test.krkg` you generated in the [Creating KRKG Files](#creating-krkg-files) section above. Optionally, if you only want to see if the first `target` frames of the race sync, you can pass `-f target`.

```bash
./kinoko test -g ghost.rkg -k test.krkg [-f target]
```

Kinoko returns `0` if the ghost matched the expected values from the `.krkg` (up to `target` frames if you passed the `-f` argument), or `1` if a physics desynchronization occurred.

#### Test Suite Analysis

To compare a collection of ghosts, create a `testCases.json` file in the root of the checkout, with test cases defined as follows:

```json
{
    "testCaseName1": {
        "rkgPath": "pathTo1.rkg",
        "krkgPath": "pathTo1.krkg",
        "targetFrame": 0
    },
    "testCaseName2": {
        "rkgPath": "pathTo2.rkg",
        "krkgPath": "pathTo2.krkg",
        "targetFrame": 1234
    }
}
```

- `rkgPath`: The ghost `.rkg` file you want to simulate
- `krkgPath`: The associated `.krkg` file generated in the [Creating KRKG Files](#creating-krkg-files) section above
- `targetFrame`: The number of frames to check sync for this ghost

`rkgPath` and `krkgPath` can be absolute, or relative to the directory containing `testCases.json`.

If `targetFrame` is `0`, or larger than the framecount stored in the `.krkg`, the entire ghost will be validated. If Kinoko reaches `targetFrame` while maintaining sync, then the test case passes.

In order for the test cases to be consumable by Kinoko, the JSON is transformed into a [test binary file `testCases.bin`](docs/TestCase.md) by running `configure.py` or `cmake --build build` again. The binary is saved to the `out` folder if using `configure.py` or the `build` folder if using CMake. You can then run Kinoko against the test suite via:

```bash
./kinoko test -s testCases.bin
```

To update the test binary after making changes to `testCases.json`, be sure to re-run `python configure.py` or `cmake --build build`, depending on which approach you took.

## Integrating `libkinoko`

If you want to link `libkinoko` from another CMake project, you can add it to your project as follows:

```cmake
cmake_minimum_required(VERSION 3.21)
project(Example CXX)

# Kinoko checked out at ./kinoko_checkout
# To build libkinoko as a shared library, set BUILD_SHARED_LIBS to ON
add_subdirectory(kinoko_checkout)

add_executable(example main.cpp)
target_link_libraries(example PRIVATE libkinoko)
```

<details>
<summary> Example Code </summary>

You can then leverage Kinoko as follows:

```c++
#include <host/Environment.hh>
#include <host/KHostSystem.hh>

#include <game/kart/KartMove.hh>
#include <game/kart/KartObject.hh>
#include <game/kart/KartObjectManager.hh>

#include <cstdio>

using namespace Kinoko;

int main() {
    // Must come first: allocates game memory and sets floating-point behavior
    Host::Init();

    KHostSystem *system = KHostSystem::CreateInstance();

    KHostSystem::Config config;
    config.course = Course::Luigi_Circuit;
    config.character = Character::Mario;
    config.vehicle = Vehicle::Standard_Kart_M;

    // Apply config and check validity
    if (!system->configure(config)) {
        return 1;
    }

    // Initialize the race with the config set above
    system->init();

    // Inputs persist until changed.
    // Raw stick values range from 0 to 14. 7 = neutral
    System::Buttons buttons;
    system->setInputsRawStick(buttons, 7, 7, System::Trick::None);

    // Gets a full start boost by waiting until frame 305
    for (int frame = 0; frame < 305; ++frame) {
        system->calc();
    }

    buttons.setBit(System::eButton::Accelerate);
    system->setInputsRawStick(buttons, 7, 7, System::Trick::None);

    for (int frame = 0; frame < 107; ++frame) {
        system->calc();
    }

    // The countdown is over, so the race should have started
    if (!system->hasRaceStarted()) {
        return 1;
    }

    printf("Race started");

    // Check start boost is active
    const Kart::KartObject *kart = Kart::KartObjectManager::Instance()->object(0);
    const Kart::KartBoost &boost = kart->move()->boost();
    if (!boost.isActive(Kart::KartBoost::Type::MiniTurbo)) {
        return 1;
    }

    printf("Start boost frames remaining: %d\n", boost.timer(Kart::KartBoost::Type::MiniTurbo));

    KHostSystem::DestroyInstance();
}
```
</details>

### Current Limitations

- Any project building `libkinoko` must also use GCC 13.1 (C++23) or newer.
- Any project linking against a pre-built `libkinoko` that includes Kinoko's headers must also use C++23.
- RTTI is only enabled by default when Kinoko is added via `add_subdirectory`. Pass `-DKINOKO_USE_RTTI=ON` to enable it in a standalone library build.
- Since the game's subsystems live as singleton objects, as well as the fact that multiple `static` member variables are used throughout the codebase, only one race can be simulated per process.

## Python Bindings

This repository also contains bindings for Python using [nanobind](https://github.com/wjakob/nanobind). The generated `kinoko` Python package allows users to simulate races frame-by-frame, read game state, and save/load savestates from a Python script. See [bindings/python/README.md](bindings/python/README.md) for requirements and build instructions.

## Performance

Kinoko has been observed to run at the following speeds in frames per second (FPS). The framerate specified is the number of frames simulated divided by the time it takes to evaluate the simulation from finishing initialization to completing the race.

| CPU | Fastest Track (rYF) | Worst Track (DDR) | Average of All Tracks |
|------|-----|-----|---------|
| Ryzen 9 7950X | 850,000 FPS | 271,000 FPS | 570,000 FPS |
| Apple M4 Pro  | 1,193,000 FPS | 391,000 FPS | 816,000 FPS |

Several optimizations have been implemented to improve performance over the base game's implementation without impacting ghost playback accuracy. See [Optimizations.md](https://vabold.github.io/Kinoko/docs/html/perfoptimization.html) for details.

### Optional Performance Improvements

You can increase performance further by passing `-march=native` to the compiler, at the cost of portability. On a Ryzen 9 7950X, this gives an average speed-up of 7.1%. Other compiler flags may improve performance depending on your CPU architecture. To enable this via CMake, you can run:

```bash
cmake -B build -G Ninja -DCMAKE_CXX_FLAGS=-march=native
```

To pass this compiler flag using `configure.py`, add `-march=native` to `target_cflags`.

During race initialization, there is a bit of overhead due to the game decompressing `.szs` archives. Pre-emptively decompressing all `.szs` files cuts initialization time by about 83%. You can quickly decompress all `.szs` files using [wszst](https://web.archive.org/web/20261019060221/https://szs.wiimm.de/wszst/) as follows:

```bash
# Run from inside the Race directory, where Common.szs lives
wszst DECOMPRESS --overwrite --dest '%P/%N.szs' '*.szs' 'Course/*.szs'
```

NOTE: This will overwrite all `.szs` files with their decompressed version. If you want to preserve your original files, be sure to create a backup before running this command.

Additionally, there is a bit of overhead involved in traversing the files and folders within a `.szs` archive. Graphics-related files and directories are not used in Kinoko, so deleting them improves race initialization time even further. Pre-emptively decompressing all archives and stripping them of unused files reduces initialization time by about 94% overall. You can accomplish this with the following commands:

```bash
# Expand each archive into a subfolder
wszst EXTRACT --overwrite '*.szs' 'Course/*.szs'

# Delete archive folders and files by navigating to the newly created subfolders.

# You can remove everything from the course archives except for *.kcl, course.kmp, and these files
# if present: kuribo.brres, heyho.brres, pakkun_f.brres, penguin_s.brres, Press.brres, bird.brres,
# and seagull.brres.

# You can remove everything from Common.szs except for the bsp folder and the following files:
# kartParam.bin, driverParam.bin, kartPartsDispParam.bin, bikePartsDispParam.bin,
# kartCameraParam.bin, ObjFlow.bin, GeoHitTableKart.bin, GeoHitTableKartObj.bin,
# driver.brres, and bombCore.brres.

# Once the unused files are deleted, create the updated archives
wszst CREATE --u8 --no-compress --overwrite --dest '%P/%N.szs' '*.d' 'Course/*.d'
```

## Contributing

The codebase uses C++ for the engine and Python for any external scripts.

Pull requests resolving an issue or element of a tracking issue should reference the issue or item in the description.

Any new C++ member variables or functions must have an accompanying Doxygen `@brief` comment, as well as `@param` comments for any function arguments and a `@return` comment for non-void functions.

Any commits should be formatted using the project's `.clang-format` file with `clang-format-23`.

## Regarding Graphics Frontends

While a GUI is not planned for the project at this time, contributors are welcome to add a graphics frontend under three conditions: the [license](LICENSE) must not change, it must not interfere with the CLI, and most importantly, it must **not** distribute any in-game assets.

## Resources

<img src="https://cdn.simpleicons.org/discord/5865F2" height="16"> [Kinoko Discord](https://discord.gg/qjt66ptQde) - Discuss development, offer suggestions, and more!

<img src="https://cdn.simpleicons.org/discord/5865F2" height="16"> [MKW-SP Discord](https://discord.gg/TPSKtyKgqD) - Request Ghidra server access and chat with contributors.

<img src="https://cdn.simpleicons.org/github/808080" height="16"> [Matching Decompilation](https://github.com/doldecomp/mkw) - A repository that compiles back into the game's original assembly.

<img src="https://mkwiiki.org/favicon.ico" height="16"> [MKWiiki](https://mkwiiki.org/wiki/Main_Page) - A wiki maintained by multiple community members, most notably used for file formats.

<img src="https://mkwtas.com/assets/img/favicon.ico" height="16"> [MKWTAS](https://mkwtas.com/) - Archive website for all published time trial Tool-Assisted Speedruns.
