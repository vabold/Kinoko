#pragma once

#include <Common.hh>

/// @brief Loading, appending to and removing files on the host's filesystem
namespace Kinoko::Abstract::File {

[[nodiscard]] u8 *Load(const char *path, size_t &size);
[[nodiscard]] u8 *LoadHost(const char *path, size_t &size);
void Append(const char *path, const char *data, size_t size);
int Remove(const char *path);

} // namespace Kinoko::Abstract::File
