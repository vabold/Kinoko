#pragma once

#include <Common.hh>

#include <egg/core/Disposer.hh>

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
    /// @details main.cc handles the executable and mode arguments, so it does not pass them here.
    virtual void parseOptions(int argc, char **argv) = 0;

protected:
    static inline KSystem *s_instance = nullptr; ///< The singleton instance of the active system
};

} // namespace Kinoko
