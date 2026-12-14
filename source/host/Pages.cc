#include "Pages.hh"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/mman.h>
#endif

#ifdef __linux__
#include <sys/personality.h>
#endif

namespace Kinoko::Host::Pages {

/// @brief Stops readable memory from implicitly being executable
/// @details Linux processes with the `READ_IMPLIES_EXEC` personality flag get executable memory
/// whenever it asks for readable memory. We want to guard against this for Kinoko. Older kernels
/// set this flag for binaries with an executable stack. This clears the flag, and only affects
/// memory allocated afterwards, so it must be called before any heap is allocated. Does nothing on
/// other platforms.
/// @note This changes settings for the whole process. If Kinoko is being used via Python bindings,
/// then the Python process and all child processes will take on these settings too.
void DenyReadImpliesExec() {
#ifdef __linux__
    const int persona = personality(0xffffffff);
    if (persona == -1) {
        PANIC("Failed to get the process personality!");
    }

    if ((persona & READ_IMPLIES_EXEC) && personality(persona & ~READ_IMPLIES_EXEC) == -1) {
        PANIC("Failed to clear READ_IMPLIES_EXEC!");
    }
#endif
}

/// @brief Allocates memory that can be read/written, but not executed
/// @param size The number of bytes to allocate
/// @return The memory, which starts on a page boundary and is zero-initialized
/// @details Panics if the memory can't be allocated. The allocated memory must later be freed with
/// @ref Free().
void *Alloc(size_t size) {
#ifdef _WIN32
    void *ptr = VirtualAlloc(nullptr, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!ptr) {
        PANIC("Failed to allocate %zu bytes!", size);
    }

    MEMORY_BASIC_INFORMATION info;
    ASSERT(VirtualQuery(ptr, &info, sizeof(info)) == sizeof(info) &&
            info.Protect == PAGE_READWRITE);
#else
#ifdef __linux__
    ASSERT(!(personality(0xffffffff) & READ_IMPLIES_EXEC));
#endif

    void *ptr = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (ptr == MAP_FAILED) {
        PANIC("Failed to allocate %zu bytes!", size);
    }
#endif

    return ptr;
}

/// @brief Frees memory from @ref Alloc()
/// @param ptr The memory, or `nullptr` to do nothing
/// @param size The number of bytes that were allocated
void Free(void *ptr, size_t size) {
    if (!ptr) {
        return;
    }

#ifdef _WIN32
    if (!VirtualFree(ptr, 0, MEM_RELEASE)) {
        PANIC("Failed to free %zu bytes!", size);
    }
#else
    if (munmap(ptr, size) != 0) {
        PANIC("Failed to free %zu bytes!", size);
    }
#endif
}

/// @brief Makes memory from @ref Alloc() read-only
/// @param ptr The memory
/// @param size The number of bytes that were allocated
void Lock(void *ptr, size_t size) {
#ifdef _WIN32
    DWORD oldProtect;
    if (!VirtualProtect(ptr, size, PAGE_READONLY, &oldProtect)) {
        PANIC("Failed to make %zu bytes read-only!", size);
    }
#else
    if (mprotect(ptr, size, PROT_READ) != 0) {
        PANIC("Failed to make %zu bytes read-only!", size);
    }
#endif
}

/// @brief Makes memory from @ref Alloc() readable and writable again
/// @param ptr The memory
/// @param size The number of bytes that were allocated
void Unlock(void *ptr, size_t size) {
#ifdef _WIN32
    DWORD oldProtect;
    if (!VirtualProtect(ptr, size, PAGE_READWRITE, &oldProtect)) {
        PANIC("Failed to make %zu bytes writable!", size);
    }
#else
    if (mprotect(ptr, size, PROT_READ | PROT_WRITE) != 0) {
        PANIC("Failed to make %zu bytes writable!", size);
    }
#endif
}

} // namespace Kinoko::Host::Pages
