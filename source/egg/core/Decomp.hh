#pragma once

#include <Common.hh>

/// @brief Decompression of Yaz0-compressed data
namespace Kinoko::EGG::Decomp {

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
/// @param src Pointer to the compressed data, starting at the Yaz0 header
/// @param dst The buffer to decompress into, at least @ref GetExpandSize() bytes long
/// @return The decompressed size
/// @pre `src` must be Yaz0-compressed
/// @note Kinoko panics if it encounters RLE compressed data such that the run length or starting
/// index is malformed (reading before the start of the output or writing past the decompressed
/// size). The base game doesn't check this.
inline s32 DecodeSZS(const u8 *src, u8 *dst) {
    s32 expandSize = GetExpandSize(src);
    s32 srcIdx = 0x10;
    u8 code = 0;

    u8 byte;

    for (s32 destIdx = 0; destIdx < expandSize; code >>= 1) {
        if (!code) {
            code = 0x80;
            byte = src[srcIdx++];
        }

        // Direct copy (code bit = 1)
        if (byte & code) {
            dst[destIdx++] = src[srcIdx++];
        }
        // RLE compressed data (code bit = 0)
        else {
            // Lower nibble of byte1 + byte2
            s32 distToDest = (src[srcIdx] << 8) | src[srcIdx + 1];
            srcIdx += sizeof(u8) * 2;
            s32 runSrcIdx = destIdx - (distToDest & 0xfff);

            // Upper nibble of byte 1
            s32 runLen = ((distToDest >> 12) == 0) ? src[srcIdx++] + 0x12 : (distToDest >> 12) + 2;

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
