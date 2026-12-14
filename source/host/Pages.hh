#pragma once

#include <Common.hh>

namespace Kinoko::Host {

/// @brief Allocates memory directly from the OS with explicit page protections
/// @details Memory from these functions can be read and written, but never executed. Kinoko's
/// heaps hold pointers that decide which code runs, such as vtable pointers, and @ref Context can
/// overwrite a heap with a saved copy. If a saved copy were corrupted, those pointers could point
/// into the heap itself, so the heap must not be executable.
namespace Pages {

void DenyReadImpliesExec();
[[nodiscard]] void *Alloc(size_t size);
void Free(void *ptr, size_t size);
void SetReadOnly(void *ptr, size_t size);
void SetReadWrite(void *ptr, size_t size);

} // namespace Pages
} // namespace Kinoko::Host
