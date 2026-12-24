#include "Stream.hh"

#include <cstring>

namespace Kinoko::EGG {

/// @brief Constructor
/// @details Sets @ref m_endian to big-endian and @ref m_index to zero.
Stream::Stream() : m_endian(std::endian::big), m_index(0) {}

/// @brief Default virtual destructor
Stream::~Stream() = default;

/// @brief Advances the index
/// @param count The number of bytes to skip
/// @pre The index must not move past the end of the stream
void Stream::skip(u32 count) {
    m_index += count;

    if (bad()) {
        WARN("Invalid stream index!");
    }
}

/// @brief Moves the index to the given position
/// @param index The new index
/// @pre `index` must not be past the end of the stream
void Stream::jump(u32 index) {
    m_index = index;

    if (bad()) {
        WARN("Invalid stream index!");
    }
}

/// @brief Reads a `u8` and advances the index by 1 byte
/// @return The value read
u8 Stream::read_u8() {
    return read<u8>();
}

/// @brief Reads a `u16` and advances the index by 2 bytes
/// @return The value read
u16 Stream::read_u16() {
    return read<u16>();
}

/// @brief Reads a `u32` and advances the index by 4 bytes
/// @return The value read
u32 Stream::read_u32() {
    return read<u32>();
}

/// @brief Reads a `u64` and advances the index by 8 bytes
/// @return The value read
u64 Stream::read_u64() {
    return read<u64>();
}

/// @brief Reads an `s8` and advances the index by 1 byte
/// @return The value read
s8 Stream::read_s8() {
    return read<s8>();
}

/// @brief Reads an `s16` and advances the index by 2 bytes
/// @return The value read
s16 Stream::read_s16() {
    return read<s16>();
}

/// @brief Reads an `s32` and advances the index by 4 bytes
/// @return The value read
s32 Stream::read_s32() {
    return read<s32>();
}

/// @brief Reads an `s64` and advances the index by 8 bytes
/// @return The value read
s64 Stream::read_s64() {
    return read<s64>();
}

/// @brief Reads an `f32` and advances the index by 4 bytes
/// @return The value read
f32 Stream::read_f32() {
    return read<f32>();
}

/// @brief Reads an `f64` and advances the index by 8 bytes
/// @return The value read
f64 Stream::read_f64() {
    return read<f64>();
}

/// @brief Writes a `u8` and advances the index by 1 byte
/// @param val The value to write
void Stream::write_u8(u8 val) {
    write(val);
}

/// @brief Writes a `u16` and advances the index by 2 bytes
/// @param val The value to write
void Stream::write_u16(u16 val) {
    write(val);
}

/// @brief Writes a `u32` and advances the index by 4 bytes
/// @param val The value to write
void Stream::write_u32(u32 val) {
    write(val);
}

/// @brief Writes a `u64` and advances the index by 8 bytes
/// @param val The value to write
void Stream::write_u64(u64 val) {
    write(val);
}

/// @brief Writes an `s8` and advances the index by 1 byte
/// @param val The value to write
void Stream::write_s8(s8 val) {
    write(val);
}

/// @brief Writes an `s16` and advances the index by 2 bytes
/// @param val The value to write
void Stream::write_s16(s16 val) {
    write(val);
}

/// @brief Writes an `s32` and advances the index by 4 bytes
/// @param val The value to write
void Stream::write_s32(s32 val) {
    write(val);
}

/// @brief Writes an `s64` and advances the index by 8 bytes
/// @param val The value to write
void Stream::write_s64(s64 val) {
    write(val);
}

/// @brief Writes an `f32` and advances the index by 4 bytes
/// @param val The value to write
void Stream::write_f32(f32 val) {
    write(val);
}

/// @brief Writes an `f64` and advances the index by 8 bytes
/// @param val The value to write
void Stream::write_f64(f64 val) {
    write(val);
}

/// @brief Reads a value and advances the index past it
/// @tparam T The type of the value
/// @return The value, converted from @ref m_endian to the host's endianness
/// @pre There must be at least `sizeof(T)` bytes left in the stream
template <ParseableType T>
T Stream::read() {
    if (!safe(sizeof(T))) {
        PANIC("Failed to read from stream!");
    }

    T val;
    read(&val, sizeof(val));
    m_index += sizeof(val);

    return parse<T>(val, m_endian);
}

/// @brief Writes a value and advances the index past it
/// @tparam T The type of the value
/// @param val The value, which is converted from the host's endianness to @ref m_endian
/// @pre There must be at least `sizeof(T)` bytes left in the stream
template <ParseableType T>
void Stream::write(T val) {
    if (!safe(sizeof(T))) {
        PANIC("Failed to write to stream!");
    }

    T parsedVal = parse<T>(val, m_endian);
    write(&parsedVal, sizeof(parsedVal));
    m_index += sizeof(parsedVal);
}

/// @brief Default constructor
/// @details Creates an empty stream with no buffer.
RamStream::RamStream() : m_buffer(nullptr), m_size(0) {}

/// @brief Constructor
/// @param buffer The buffer to stream
/// @param size The size of the buffer in bytes
RamStream::RamStream(const void *buffer, u32 size) {
    setBufferAndSize(const_cast<void *>(buffer), size);
}

/// @brief Default virtual destructor
RamStream::~RamStream() = default;

/// @brief Copies bytes from the buffer at the current index, without advancing the index
/// @param output The buffer to copy into
/// @param size The number of bytes to copy
void RamStream::read(void *output, u32 size) {
    u8 *buffer = reinterpret_cast<u8 *>(output);
    for (size_t i = 0; i < size; ++i) {
        buffer[i] = m_buffer[m_index + i];
    }
}

/// @brief Copies bytes into the buffer at the current index, without advancing the index
/// @param input The buffer to copy from
/// @param size The number of bytes to copy
void RamStream::write(const void *input, u32 size) {
    const u8 *buffer = reinterpret_cast<const u8 *>(input);
    for (size_t i = 0; i < size; ++i) {
        m_buffer[m_index + i] = buffer[i];
    }
}

/// @brief Checks whether the index is at the end of the buffer
/// @return Whether @ref m_index equals @ref m_size
bool RamStream::eof() const {
    return m_index == m_size;
}

/// @brief Checks whether the given number of bytes can be read or written from the index
/// @param size The number of bytes to check
/// @return Whether @ref m_index plus `size` is at most @ref m_size
bool RamStream::safe(u32 size) const {
    return m_index + size <= m_size;
}

/// @brief Checks whether the index is past the end of the buffer
/// @return Whether @ref m_index is greater than @ref m_size
bool RamStream::bad() const {
    return m_index > m_size;
}

/// @brief Reads a null-terminated string and advances the index past the terminator
/// @return A pointer to the string inside the buffer
/// @pre The string's null terminator must be inside the buffer
const char *RamStream::read_string() {
    if (bad()) {
        PANIC("Cannot read string from stream because index is beyond the buffer's size");
    }

    const char *ret = reinterpret_cast<char *>(m_buffer + m_index);

    size_t remaining = m_size - m_index;
    size_t len = strnlen(ret, remaining);

    if (len == remaining) {
        PANIC("String is not null-terminated within the stream!");
    }

    m_index += len + 1;
    return ret;
}

/// @brief Splits off the next bytes of the stream into their own stream
/// @param size The number of bytes to split off
/// @return A stream over the `size` bytes starting at the current index
/// @pre There must be at least `size` bytes left in the stream
/// @details Advances this stream's index past the split bytes. The new stream shares this stream's
/// buffer, starts at index 0, and shares the same endianness as this stream.
RamStream RamStream::split(u32 size) {
    if (!safe(size)) {
        PANIC("Cannot split stream into length %u bytes!", size);
    }

    RamStream stream = RamStream(m_buffer + m_index, size);
    stream.m_endian = m_endian;
    m_index += size;

    return stream;
}

} // namespace Kinoko::EGG
