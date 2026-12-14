#include "Option.hh"

#include <cstring>

namespace Kinoko::Host::Option {

/// @brief Gets the flag that an argument represents
/// @param arg The command line argument to check
/// @return The flag, @ref EOption::Invalid if `arg` starts with `-` but isn't a known flag, or
/// `std::nullopt` if `arg` isn't a flag
/// @details Long flags (`--ghost`) must match exactly. Short flags (`-g`) are case-insensitive,
/// and only the character after the `-` is checked.
std::optional<EOption> CheckFlag(const char *arg) {
    ASSERT(arg);
    if (arg[0] != '-') {
        return std::nullopt;
    }

    // Verbose flag
    if (arg[1] == '-') {
        const char *verbose_arg = &arg[2];

        if (strcmp(verbose_arg, "suite") == 0) {
            return EOption::Suite;
        }

        if (strcmp(verbose_arg, "ghost") == 0) {
            return EOption::Ghost;
        }

        if (strcmp(verbose_arg, "krkg") == 0) {
            return EOption::KRKG;
        }

        if (strcmp(verbose_arg, "framecount") == 0) {
            return EOption::TargetFrame;
        }

        if (strcmp(verbose_arg, "help") == 0) {
            return EOption::Help;
        }

        if (strcmp(verbose_arg, "version") == 0) {
            return EOption::Version;
        }

        return EOption::Invalid;
    } else {
        switch (arg[1]) {
        case 'S':
        case 's':
            return EOption::Suite;
        case 'G':
        case 'g':
            return EOption::Ghost;
        case 'K':
        case 'k':
            return EOption::KRKG;
        case 'F':
        case 'f':
            return EOption::TargetFrame;
        case 'H':
        case 'h':
            return EOption::Help;
        case 'V':
        case 'v':
            return EOption::Version;
        default:
            return EOption::Invalid;
        }
    }

    // This is unreachable
    return std::nullopt;
}

} // namespace Kinoko::Host::Option
