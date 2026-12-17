#pragma once

/// @file Bindings.hh
/// @brief Shared declarations for the _kinoko Python module
/// @details Each bindings file mirrors a directory in source/ and registers its classes into the
/// Python submodule for their C++ namespace (e.g. Kinoko::Kart namespace -> kinoko.kart submodule).

#include <Common.hh>

#include <nanobind/nanobind.h>

namespace nb = nanobind;

/// @brief Houses the bindings that enable a Python script to interface with Kinoko
namespace Kinoko::Bindings {

/// @brief Creates the bindings for @ref Common.hh
/// @param kinoko The top-level `kinoko` module
/// @details Defined in @ref common.cc
void BindCommon(nb::module_ &kinoko);

} // namespace Kinoko::Bindings
