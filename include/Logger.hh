#pragma once

/// @file Logger.hh
/// @brief Macros for assertions, panics and log messages
/// @details Every message is prefixed with the file name and line number it came from.

#include <cstdio>
#include <cstdlib>

/// @brief Converts a macro argument to a string literal without expanding it
#define TOSTRINGIMPL(x) #x

/// @brief Converts a macro argument to a string literal after expanding it
#define TOSTRING(x) TOSTRINGIMPL(x)

/// @brief The name of the current source file
/// @details Uses `__FILE_NAME__` (the name without its directory) if the compiler supports it, and
/// falls back to `__FILE__` otherwise.
#ifdef __FILE_NAME__
#define FILE_NAME __FILE_NAME__
#else
#define FILE_NAME __FILE__
#endif

/// @brief Compile-time assertion whose message includes the file name and line number
#define STATIC_ASSERT(e) static_assert(e, "[" FILE_NAME ":" TOSTRING(__LINE__) "] ASSERT: " #e)

/// @brief Runtime assertion that logs the failed expression and aborts
#define RUNTIME_ASSERT(e) \
    do { \
        if (!(e)) { \
            printf("[" FILE_NAME ":" TOSTRING(__LINE__) "] ASSERT: " #e "\n"); \
            abort(); \
        } \
    } while (0)

/// @brief The default assertion, which is only checked in debug builds
/// @details In debug builds, this is the same as @ref RUNTIME_ASSERT. In release builds, `e` is
/// still evaluated, but its result is discarded.
#ifdef BUILD_DEBUG
#define ASSERT(e) RUNTIME_ASSERT(e)
#else
#define ASSERT(e) static_cast<void>(e)
#endif

/// @brief Logs a formatted message and aborts
#define PANIC(m, ...) \
    do { \
        printf("[" FILE_NAME ":" TOSTRING(__LINE__) "] PANIC: " m "\n", ##__VA_ARGS__); \
        abort(); \
    } while (0)

/// @brief Logs a formatted warning without aborting
#define WARN(m, ...) \
    do { \
        printf("[" FILE_NAME ":" TOSTRING(__LINE__) "] WARN: " m "\n\n", ##__VA_ARGS__); \
    } while (0)

/// @brief Logs a formatted informational message
#define REPORT(m, ...) \
    do { \
        printf("[" FILE_NAME ":" TOSTRING(__LINE__) "] REPORT: " m "\n", ##__VA_ARGS__); \
    } while (0)

/// @brief Logs a formatted debug message. Compiled out of release builds
#ifdef BUILD_DEBUG
#define DEBUG(m, ...) \
    do { \
        printf("[" FILE_NAME ":" TOSTRING(__LINE__) "] DEBUG: " m "\n", ##__VA_ARGS__); \
    } while (0)
#else
#define DEBUG(m, ...)
#endif
