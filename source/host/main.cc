#include "host/KReplaySystem.hh"
#include "host/KTestSystem.hh"
#include "host/Option.hh"
#include "host/Pages.hh"

#include <egg/core/ExpHeap.hh>

#include <Version.hh>

#include <algorithm>
#include <array>
#include <concepts>
#include <string_view>

/// @file main.cc
/// @brief The entrypoint of the program

using namespace Kinoko;

#if defined(__arm64__) || defined(__aarch64__)
/// @brief Makes the CPU treat denormal floats as zero
static void FlushDenormalsToZero() {
    uint64_t fpcr;
    asm("mrs %0,   fpcr" : "=r"(fpcr));
    asm("msr fpcr, %0" ::"r"(fpcr | (1 << 24)));
}
#elif defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <immintrin.h>

/// @brief Makes the CPU treat denormal floats as zero
static void FlushDenormalsToZero() {
    _MM_SET_DENORMALS_ZERO_MODE(_MM_DENORMALS_ZERO_ON);
}
#endif

/// @brief A mode name, its description and usage, and the function that creates its system
struct ModeEntry {
    std::string_view name;        ///< The mode argument
    std::string_view description; ///< The description shown in the help message
    std::string_view help;        ///< The mode's command line usage
    KSystem *(*create)();         ///< Creates the mode's system
};

/// @brief A system that can be listed as a mode
/// @tparam T The system type
template <typename T>
concept Mode = std::derived_from<T, KSystem> && requires {
    { T::HELP } -> std::convertible_to<std::string_view>;
    { T::CreateInstance() } -> std::convertible_to<KSystem *>;
};

/// @brief Creates the entry for a mode
/// @tparam T The mode's system
/// @param name The mode argument
/// @param description The description shown in the help message
/// @return The mode's entry
template <Mode T>
consteval ModeEntry MakeMode(std::string_view name, std::string_view description) {
    return {name, description, T::HELP, []() -> KSystem * { return T::CreateInstance(); }};
}

/// @brief The modes that can be passed as the first argument
static constexpr std::array MODE_MAP = {
        MakeMode<KTestSystem>("test", "Validate ghosts frame-by-frame against reference data"),
        MakeMode<KReplaySystem>("replay", "Replay a ghost and verify its lap and final race times"),
};

/// @brief Finds the entry for a mode
/// @param mode The mode name
/// @return The mode's entry, or `nullptr` if the mode doesn't exist
static const ModeEntry *FindMode(std::string_view mode) {
    auto it = std::ranges::find(MODE_MAP, mode, &ModeEntry::name);
    return it != MODE_MAP.end() ? &*it : nullptr;
}

static void *s_memorySpace = nullptr;   ///< The memory block that every heap is allocated from
static EGG::Heap *s_rootHeap = nullptr; ///< The root heap, which spans `s_memorySpace`

/// @brief Allocates `s_memorySpace` and creates the root heap in it
/// @details `s_memorySpace` can be read and written, but not executed (see
/// @ref Kinoko::Host::Pages). The root heap becomes the current heap and the scene manager's root
/// heap.
static void InitMemory() {
    Host::Pages::DenyReadImpliesExec();

    s_memorySpace = Host::Pages::Alloc(MEMORY_SPACE_SIZE);
    s_rootHeap = EGG::ExpHeap::Create(s_memorySpace, MEMORY_SPACE_SIZE, DEFAULT_OPT);
    s_rootHeap->setName("EGGRoot");
    s_rootHeap->becomeCurrentHeap();

    EGG::SceneManager::SetRootHeap(s_rootHeap);
}

/// @brief Prints the usage of Kinoko and lists its modes
/// @param stream The stream to print to
static void PrintHelp(FILE *stream) {
    fprintf(stream,
            "Usage: kinoko <mode> [options]\n"
            "       kinoko help [mode]\n"
            "\n"
            "Modes:\n");

    for (const auto &entry : MODE_MAP) {
        fprintf(stream, "  %-8.*s%.*s\n", static_cast<int>(entry.name.size()), entry.name.data(),
                static_cast<int>(entry.description.size()), entry.description.data());
    }

    fprintf(stream,
            "\n"
            "Options:\n"
            "  -h, --help     Show this help message\n"
            "  -v, --version  Show the version and commit hash\n"
            "\n"
            "Run 'kinoko <mode> --help' for mode-specific options.\n"
            "\n"
            "Environment Variables:\n"
            "  KINOKO_FILESYSTEM_ROOT  Directory containing the game's filesystem's Race folder\n"
            "                          (defaults to the current working directory)\n");
}

/// @brief Prints the version and commit hash Kinoko was built from
static void PrintVersion() {
    printf("Kinoko %s\nCommit: %s\n", Version::GIT_VERSION, Version::GIT_COMMIT_HASH);
}

/// @brief Handles `kinoko help [mode]`
/// @param argc The number of arguments after "help"
/// @param argv The arguments after "help"
/// @return The process exit code
static int RunHelp(int argc, char **argv) {
    if (argc < 1) {
        PrintHelp(stdout);
        return 0;
    }

    const ModeEntry *entry = FindMode(argv[0]);
    if (!entry) {
        fprintf(stderr, "Error: Invalid mode '%s'!\n\n", argv[0]);
        PrintHelp(stderr);
        return 1;
    }

    fwrite(entry->help.data(), 1, entry->help.size(), stdout);
    return 0;
}

/// @brief Runs Kinoko
/// @param argc The number of arguments
/// @param argv The arguments: the executable, the mode, and then the mode's options
/// @return 0 if the run succeeded, or 1 otherwise
/// @details Creates the system for the mode, then parses its options, initializes it, and runs it.
/// Prints the help message instead if no mode is given, if the mode is invalid, or if the help
/// flag is passed as the first argument or immediately after the mode. Prints the version instead
/// if the version flag is passed as the first argument.
int main(int argc, char **argv) {
    FlushDenormalsToZero();
    InitMemory();

    if (argc < 2) {
        PrintHelp(stderr);
        return 1;
    }

    // The first argument is the executable, so we ignore it
    // The second argument is the mode
    const std::string_view mode = argv[1];

    const std::optional<Host::EOption> flag = Host::Option::CheckFlag(argv[1]);

    if (flag == Host::EOption::Help) {
        PrintHelp(stdout);
        return 0;
    }

    if (flag == Host::EOption::Version) {
        PrintVersion();
        return 0;
    }

    if (mode == "help") {
        return RunHelp(argc - 2, argv + 2);
    }

    const ModeEntry *entry = FindMode(mode);
    if (!entry) {
        fprintf(stderr, "Error: Invalid mode '%s'!\n\n", argv[1]);
        PrintHelp(stderr);
        return 1;
    }

    if (argc > 2 && Host::Option::CheckFlag(argv[2]) == Host::EOption::Help) {
        fwrite(entry->help.data(), 1, entry->help.size(), stdout);
        return 0;
    }

    KSystem *sys = entry->create();

    if (!sys->parseOptions(argc - 2, argv + 2)) {
        fwrite(entry->help.data(), 1, entry->help.size(), stderr);
        return 1;
    }

    sys->init();
    return sys->run() ? 0 : 1;
}
