#pragma once

#include <Common.hh>

// Credit: kiwi515/ogws

namespace Kinoko::Abstract::g3d {

/// @brief The header at the start of each block in a `.brres` file
struct ResBlockHeaderData {
    u32 signature; ///< The block's signature, such as `CHR0`
    u32 size;      ///< The size of the block, in bytes
};

STATIC_ASSERT(sizeof(ResBlockHeaderData) == 0x8);

/// @brief The header at the start of a `.brres` file
struct ResFileHeaderData {
    u32 signature;  ///< Always `bres`
    u16 byteOrder;  ///< The byte order mark, always 0xFEFF
    u16 version;    ///< The file format's version
    u32 fileSize;   ///< The size of the file, in bytes
    u16 headerSize; ///< The size of this header, which is also the offset to the root section
    u16 dataBlocks; ///< The number of sections in the file, including the root section
};

STATIC_ASSERT(sizeof(ResFileHeaderData) == 0x10);

} // namespace Kinoko::Abstract::g3d
