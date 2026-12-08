#pragma once

#include <cstddef>
#include <cstdint>

namespace Kinoko {

// We can't include Common.hh, because we have a cyclic dependency
// Instead, we redefine the types for use in memory code
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef float f32;
typedef double f64;

} // namespace Kinoko

/// @brief An abstraction of the RVL MEM library's heaps, lists and address helpers
namespace Kinoko::Abstract::Memory {

/// @brief Converts a pointer to its address
/// @param p The pointer
/// @return The address
[[nodiscard]] inline uintptr_t GetAddrNum(const void *p) {
    return reinterpret_cast<uintptr_t>(p);
}

/// @brief Converts an address to a pointer
/// @param n The address
/// @return The pointer
[[nodiscard]] inline void *GetAddrPtr(uintptr_t n) {
    return reinterpret_cast<void *>(n);
}

/// @brief Moves a pointer forward by a number of bytes
/// @param p The pointer
/// @param offset The number of bytes
/// @return The pointer plus `offset` bytes
[[nodiscard]] inline void *AddOffset(const void *p, size_t offset) {
    return GetAddrPtr(GetAddrNum(p) + offset);
}

/// @brief Moves a pointer back by a number of bytes
/// @param p The pointer
/// @param offset The number of bytes
/// @return The pointer minus `offset` bytes
[[nodiscard]] inline void *SubOffset(const void *p, size_t offset) {
    return GetAddrPtr(GetAddrNum(p) - offset);
}

/// @brief Rounds a value up to a multiple of an alignment
/// @param value The value
/// @param alignment The alignment, which must be a power of 2
/// @return The smallest multiple of `alignment` that is at least `value`
[[nodiscard]] inline uintptr_t RoundUp(uintptr_t value, uintptr_t alignment) {
    return (value + alignment - 1) & ~(alignment - 1);
}

/// @brief Rounds a pointer up to a multiple of an alignment
/// @param ptr The pointer
/// @param alignment The alignment, which must be a power of 2
/// @return The lowest address that is at least `ptr` and a multiple of `alignment`
[[nodiscard]] inline void *RoundUp(void *ptr, uintptr_t alignment) {
    return GetAddrPtr(RoundUp(GetAddrNum(ptr), alignment));
}

/// @brief Rounds a value down to a multiple of an alignment
/// @param value The value
/// @param alignment The alignment, which must be a power of 2
/// @return The largest multiple of `alignment` that is at most `value`
[[nodiscard]] inline uintptr_t RoundDown(uintptr_t value, uintptr_t alignment) {
    return value & ~(alignment - 1);
}

/// @brief Rounds a pointer down to a multiple of an alignment
/// @param ptr The pointer
/// @param alignment The alignment, which must be a power of 2
/// @return The highest address that is at most `ptr` and a multiple of `alignment`
[[nodiscard]] inline void *RoundDown(void *ptr, uintptr_t alignment) {
    return GetAddrPtr(RoundDown(GetAddrNum(ptr), alignment));
}

} // namespace Kinoko::Abstract::Memory
