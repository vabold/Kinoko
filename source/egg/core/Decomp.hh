#pragma once

#include <Common.hh>

/// @brief Decompression of Yaz0-compressed data
namespace Kinoko::EGG::Decomp {

/// @brief The size of the Yaz-0 header in a compressed archive or RKG file.
static constexpr size_t YAZ_HEADER_SIZE = 0x10;

/// @addr{0x802198F8}
/// @brief Checks if the given data is compressed, indicated by the first three bytes being set to
/// `Yaz`
/// @param src Pointer to the data to check
/// @return `true` if the data is compressed, `false` otherwise
/// @details In the base game, this function normally returns an enum to account for other
/// compression formats (`ASH` / `ASR`). We only need to handle Yaz0 compression for Kinoko.
[[nodiscard]] inline constexpr bool CheckCompressed(const u8 *src) {
    return src[0] == 'Y' && src[1] == 'a' && src[2] == 'z';
}

/// @addr{0x8021997C}
/// @brief Gets the decompressed size of Yaz0-compressed data
/// @param src Pointer to the compressed data
/// @return The decompressed size from the Yaz0 header, or -1 if the data isn't compressed
[[nodiscard]] inline constexpr s32 GetExpandSize(const u8 *src) {
    return CheckCompressed(src) ? form<s32>(&src[4]) : -1;
}

/// @addr{0x80218C2C}
/// @brief Decompresses Yaz0-compressed data
/// @param src Span of the compressed data, starting at the Yaz0 header
/// @param dst The buffer to decompress into, at least @ref GetExpandSize() bytes long
/// @return The decompressed size
/// @pre `src` must be Yaz0-compressed
/// @note Kinoko adds a few panics to enforce buffer read/write safety which the base game does not
/// implement:
/// - Panic if we encounter RLE compressed data such that the run length or starting index is
/// malformed (reading before the start of the output or writing past the decompressed size)
/// - Panic if `src` ends before the decompressed size is reached
inline s32 DecodeSZS(std::span<const u8> src, u8 *dst) {
    if (src.size() < YAZ_HEADER_SIZE) {
        PANIC("Truncated compressed SZS data.");
    }

    s32 expandSize = GetExpandSize(src.data());
    size_t srcIdx = YAZ_HEADER_SIZE;
    u8 code = 0;
    u8 byte;

    // Reads the next byte of compressed data, panicking if doing so would read past the end of src
    auto NextByte = [&src, &srcIdx]() {
        if (srcIdx >= src.size()) {
            PANIC("Truncated compressed SZS data.");
        }

        return src[srcIdx++];
    };

    for (s32 destIdx = 0; destIdx < expandSize; code >>= 1) {
        if (!code) {
            code = 0x80;
            byte = NextByte();
        }

        // Direct copy (code bit = 1)
        if (byte & code) {
            dst[destIdx++] = NextByte();
        }
        // RLE compressed data (code bit = 0)
        else {
            // Lower nibble of byte1 + byte2
            s32 distToDest = NextByte() << 8;
            distToDest |= NextByte();
            s32 runSrcIdx = destIdx - (distToDest & 0xfff);

            // Upper nibble of byte 1
            s32 runLen = ((distToDest >> 12) == 0) ? NextByte() + 0x12 : (distToDest >> 12) + 2;

            for (; runLen > 0; runLen--, destIdx++, runSrcIdx++) {
                if (destIdx >= expandSize) {
                    PANIC("Malformed compressed SZS data.");
                }

                if (runSrcIdx < 1) {
                    PANIC("Malformed compressed SZS data.");
                }

                dst[destIdx] = dst[runSrcIdx - 1];
            }
        }
    }
    return expandSize;
}

} // namespace Kinoko::EGG::Decomp
