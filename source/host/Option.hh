#pragma once

#include <Common.hh>

#include <optional>

namespace Kinoko::Host {

/// @brief The command line flags accepted by Kinoko's modes
enum class EOption {
    Invalid = -1, ///< An unrecognized flag
    Suite,        ///< `-s`/`--suite`: the test suite file to run
    Ghost,        ///< `-g`/`--ghost`: the ghost `.rkg` file to use
    KRKG,         ///< `-k`/`--krkg`: the `.krkg` file to test against
    TargetFrame,  ///< `-f`/`--framecount`: the last frame to test
    Help,         ///< `-h`/`--help`: print the mode's usage
    Version,      ///< `-v`/`--version`: print Kinoko's version and commit hash
};

/// @brief Parses command line flags
namespace Option {

[[nodiscard]] std::optional<EOption> CheckFlag(const char *arg);

} // namespace Option
} // namespace Kinoko::Host
