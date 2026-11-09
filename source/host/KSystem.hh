#pragma once

#include <Common.hh>

#include <egg/core/Disposer.hh>

#include <cstdarg>

namespace Kinoko {

/// @brief Base interface for a Kinoko system
/// @details A system is the host-side driver for one of Kinoko's modes. It parses the mode's
/// command line options, initializes the scene, and runs frames until it is finished. Systems are
/// singletons, created in main.cc according to the mode argument.
class KSystem : EGG::Disposer {
public:
    /// @brief Default virtual destructor
    virtual ~KSystem() = default;

    /// @brief Initializes the system
    virtual void init() = 0;

    /// @brief Executes a frame
    virtual void calc() = 0;

    /// @brief Executes a run
    /// @return Whether the run was successful or not
    virtual bool run() = 0;

    /// @brief Parses non-generic command line options
    /// @param argc The number of arguments
    /// @param argv The arguments
    /// @return Whether the options are valid
    /// @details main.cc handles the executable and mode arguments, so it does not pass them here.
    /// If the options are invalid, an error has been printed to `stderr`, and main.cc prints the
    /// mode's help message.
    [[nodiscard]] virtual bool parseOptions(int argc, char **argv) = 0;

protected:
    /// @brief Prints a command line option error to `stderr`
    /// @param fmt The printf-style format of the error message
    /// @return `false`, so that @ref parseOptions() can return the result directly
    [[nodiscard]] static bool OptionError(const char *fmt, ...) {
        va_list args;
        va_start(args, fmt);
        fprintf(stderr, "Error: ");
        vfprintf(stderr, fmt, args);
        fprintf(stderr, "\n\n");
        va_end(args);

        return false;
    }

    static inline KSystem *s_instance = nullptr; ///< The singleton instance of the active system
};

} // namespace Kinoko
