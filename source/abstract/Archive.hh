#pragma once

#include <Common.hh>

/// @brief An abstraction of components from the nw4r and RVL libraries
namespace Kinoko::Abstract {

/// @brief A handle to an archive (.arc) file in memory, used to look up the files inside it
/// @details An archive holds a flat array of nodes, each of which is a directory or a file, then a
/// table of the nodes' names, then the files' data. The nodes are in depth-first order, so a
/// directory's contents directly follow it. The first node is always the root directory.
class ArchiveHandle {
public:
    /// @brief The archive's header
    struct RawArchive {
        /// @brief Checks that the archive starts with the archive signature
        /// @return `true` if the signature is valid, `false` otherwise
        [[nodiscard]] bool isValidSignature() const {
            constexpr u32 ARC_SIGNATURE = 0x55AA382D;

            return parse<u32>(signature) == ARC_SIGNATURE;
        }

        u32 signature;   ///< Always 0x55AA382D
        u32 nodesOffset; ///< The offset from the start of the archive to the first node
        u32 nodesSize;   ///< The size of the nodes and the name table, in bytes
        u32 filesOffset; ///< The offset from the start of the archive to the first file's data
    };

    /// @brief A directory or a file in the archive
    struct Node {
        /// @brief Checks whether this node is a directory
        /// @return `true` if the node is a directory, `false` if it's a file
        [[nodiscard]] bool isDirectory() const {
            return !!(str[0]);
        }

        /// @brief Gets the offset of the node's name in the name table
        /// @return The offset in bytes
        [[nodiscard]] u32 stringOffset() const {
            return parse<u32>(val) & 0xFFFFFF;
        }

        /// @brief The node's type and the offset of its name
        /// @details The first byte is 1 for a directory or 0 for a file. The other three bytes are
        /// the offset of the node's name in the name table.
        union {
            u32 val;   ///< The type and name offset as one big-endian value
            u8 str[4]; ///< The type and name offset as bytes
        };

        /// @brief The directory or file data, depending on the node's type
        union {
            /// @brief The data of a directory node
            struct {
                u32 parent; ///< The index of the parent directory's node
                /// @brief The index of the first node after this directory's contents
                /// @details For the root node, this is the number of nodes in the archive.
                u32 next;
            } directory;

            /// @brief The data of a file node
            struct {
                u32 startAddress; ///< The offset from the start of the archive to the file's data
                u32 length;       ///< The size of the file's data in bytes
            } file;
        };
    };

    // Each node is a fixed-size array element in the archive
    STATIC_ASSERT(sizeof(Node) == 0xC);

    /// @brief Where a file's data is in the archive
    struct FileInfo {
        u32 startOffset; ///< The offset from the start of the archive to the file's data
        u32 length;      ///< The size of the file's data in bytes
    };

    ArchiveHandle(std::span<u8> archiveData);

    [[nodiscard]] s32 convertPathToEntryId(const char *path) const;
    bool open(s32 entryId, FileInfo &info) const;

    /// @beginGetters

    /// @addr{0x80124CC0}
    /// @brief Gets a pointer to a file's data
    /// @param info The file's location, from @ref open()
    /// @return A pointer to the start of the file's data
    [[nodiscard]] void *getFileAddress(const FileInfo &info) const {
        return static_cast<u8 *>(m_startAddress) + info.startOffset;
    }

    /// @brief Gets a node by its index
    /// @param entryId The node's index
    /// @return A pointer to the node
    [[nodiscard]] Node *node(s32 entryId) const {
        return &m_nodes[entryId];
    }

    /// @brief Gets the start of the archive
    /// @return A pointer to the start of the archive in memory
    [[nodiscard]] void *startAddress() const {
        return m_startAddress;
    }

    /// @endGetters

private:
    [[nodiscard]] Node *initNodes() const;

    [[nodiscard]] static void *Validate(std::span<u8> archive);

    void *const m_startAddress;  ///< The start of the archive in memory
    Node *const m_nodes;         ///< The archive's nodes, starting with the root directory
    const u32 m_count;           ///< The number of nodes in the archive
    const char *const m_strings; ///< The name table, which directly follows the last node
};

} // namespace Kinoko::Abstract
