#pragma once

#include <Common.hh>

namespace Kinoko::EGG {

/// @brief A stream of data, abstracted to allow for continuous seeking
/// @details Reads and writes advance @ref m_index, and multi-byte values are converted between
/// @ref m_endian and the host's endianness.
class Stream {
public:
    Stream();
    virtual ~Stream();

    /// @brief Copies bytes from the stream at the current index, without advancing the index
    /// @param output The buffer to copy into
    /// @param size The number of bytes to copy
    virtual void read(void *output, u32 size) = 0;

    /// @brief Copies bytes into the stream at the current index, without advancing the index
    /// @param input The buffer to copy from
    /// @param size The number of bytes to copy
    virtual void write(const void *input, u32 size) = 0;

    /// @brief Checks whether the index is at the end of the stream
    /// @return Whether the index is at the end of the stream
    [[nodiscard]] virtual bool eof() const = 0;

    /// @brief Checks whether the given number of bytes can be read or written from the index
    /// @param size The number of bytes to check
    /// @return Whether `size` bytes fit between the index and the end of the stream
    [[nodiscard]] virtual bool safe(u32 size) const = 0;

    /// @brief Checks whether the index is past the end of the stream
    /// @return Whether the index is past the end of the stream
    [[nodiscard]] virtual bool bad() const = 0;

    void skip(u32 count);
    void jump(u32 index);

    /// @beginSetters

    /// @brief Sets the endianness of the stream's data
    /// @param endian The endianness of the stream's data
    void setEndian(std::endian endian) {
        m_endian = endian;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Gets the current index
    /// @return The current index, @ref m_index
    [[nodiscard]] u32 index() const {
        return m_index;
    }

    /// @endGetters

    [[nodiscard]] u8 read_u8();
    [[nodiscard]] u16 read_u16();
    [[nodiscard]] u32 read_u32();
    [[nodiscard]] u64 read_u64();
    [[nodiscard]] s8 read_s8();
    [[nodiscard]] s16 read_s16();
    [[nodiscard]] s32 read_s32();
    [[nodiscard]] s64 read_s64();
    [[nodiscard]] f32 read_f32();
    [[nodiscard]] f64 read_f64();

    void write_u8(u8 val);
    void write_u16(u16 val);
    void write_u32(u32 val);
    void write_u64(u64 val);
    void write_s8(s8 val);
    void write_s16(s16 val);
    void write_s32(s32 val);
    void write_s64(s64 val);
    void write_f32(f32 val);
    void write_f64(f64 val);

protected:
    std::endian m_endian; ///< The endianness of the stream's data
    u32 m_index;          ///< The offset of the next read or write

private:
    template <ParseableType T>
    [[nodiscard]] T read();

    template <ParseableType T>
    void write(T val);
};

/// @brief A stream of data stored in memory
/// @details RamStream solves two problems:
/// 1. Inconsistent endianness across Kinoko clients.
/// 2. Having to maintain pointer arithmetic while reading in various data types.
/// We specify the endianness of the data in the stream, and the stream will handle the rest.
/// @note The stream doesn't own its buffer.
class RamStream : public Stream {
public:
    RamStream();
    RamStream(const void *buffer, u32 size);
    ~RamStream() override;

    void read(void *output, u32 size) override;
    void write(const void *input, u32 size) override;
    [[nodiscard]] bool eof() const override;
    [[nodiscard]] bool safe(u32 size) const override;
    [[nodiscard]] bool bad() const override;

    [[nodiscard]] const char *read_string();
    [[nodiscard]] RamStream split(u32 size);

    /// @beginSetters

    /// @brief Sets the buffer that the stream reads from and writes to
    /// @param buffer The buffer
    /// @param size The size of the buffer in bytes
    /// @details Doesn't reset the index.
    void setBufferAndSize(void *buffer, u32 size) {
        m_buffer = reinterpret_cast<u8 *>(buffer);
        m_size = size;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Gets the start of the buffer
    /// @return A pointer to the start of the buffer, @ref m_buffer
    [[nodiscard]] u8 *data() {
        return m_buffer;
    }

    /// @brief Gets the buffer at the current index
    /// @return A pointer to the byte at @ref m_index
    [[nodiscard]] u8 *dataAtIndex() {
        return m_buffer + m_index;
    }

    /// @endGetters

private:
    u8 *m_buffer; ///< The buffer that the stream reads from and writes to
    u32 m_size;   ///< The size of @ref m_buffer in bytes
};

} // namespace Kinoko::EGG
