#include "Archive.hh"

#include <cstring>

namespace Kinoko::Abstract {

/// @addr{0x80124500}
/// @brief Constructor
/// @param archiveStart The start of the archive in memory
/// @details Panics if the archive's signature is invalid.
ArchiveHandle::ArchiveHandle(void *archiveStart)
    : m_startAddress(archiveStart),
      m_nodes(initNodes()),
      m_count(parse<u32>(node(0)->directory.next)),
      m_strings(reinterpret_cast<const char *>(&m_nodes[m_count])) {}

/// @addr{0x80124894}
/// @brief Finds the node at a path in the archive
/// @param path The path. A leading slash starts from the root directory, as does a path without
/// one. `.` and `..` are supported
/// @return The node's index, or -1 if the path doesn't exist
s32 ArchiveHandle::convertPathToEntryId(const char *path) const {
    u32 entryId = 0;

    while (true) {
        // End search
        if (path[0] == '\0') {
            return entryId;
        }

        // Send initial slash to root directory
        if (path[0] == '/') {
            entryId = 0;
            path++;
            continue;
        }

        // Handle special cases
        if (path[0] == '.') {
            if (path[1] == '.') {
                if (path[2] == '/') {
                    entryId = parse<u32>(node(entryId)->directory.parent);
                    path += 3;
                    continue;
                } else if (path[2] == '\0') {
                    return parse<u32>(node(entryId)->directory.parent);
                } else {
                    // Malformed "..*" case
                    return -1;
                }
            } else if (path[1] == '/') {
                path += 2;
                continue;
            } else if (path[1] == '\0') {
                return entryId;
            }
        }

        // Main search
        const char *nameEnd = path;
        for (; nameEnd[0] != '\0' && nameEnd[0] != '/'; nameEnd++) {}

        bool endOfPath = nameEnd[0] == '\0';
        s32 nameLength = nameEnd - path;

        bool found = false;
        const u32 anchor = entryId++;
        while (entryId < parse<u32>(node(anchor)->directory.next)) {
            if (!node(entryId)->isDirectory() && !endOfPath) {
                entryId++;
                continue;
            }

            const char *entryName = m_strings + node(entryId)->stringOffset();

            if (entryName[0] == '.' && entryName[1] == '\0') {
                entryId++;
                continue;
            }

            if (strncmp(path, entryName, nameLength) == 0 && entryName[nameLength] == '\0') {
                found = true;
                break;
            }

            // Skip the entry's whole subtree if it's a directory
            const Node *entry = node(entryId);
            entryId = entry->isDirectory() ? parse<u32>(entry->directory.next) : entryId + 1;
        }

        if (!found) {
            return -1;
        }

        if (endOfPath) {
            return entryId;
        }

        path += nameLength + 1;
    }
}

/// @addr{0x80124844}
/// @brief Gets where a file's data is in the archive
/// @param entryId The index of the file's node, from @ref convertPathToEntryId()
/// @param info Set to the file's location, if the node is a file
/// @return `true` if the node exists and is a file, `false` otherwise
bool ArchiveHandle::open(s32 entryId, FileInfo &info) const {
    if (entryId < 0 || static_cast<u32>(entryId) >= m_count) {
        return false;
    }

    auto *node_ = node(entryId);
    if (node_->isDirectory()) {
        return false;
    }

    info.startOffset = parse<u32>(node_->file.startAddress);
    info.length = parse<u32>(node_->file.length);
    return true;
}

/// @brief Finds the archive's nodes
/// @return A pointer to the first node
/// @details Called by the constructor once @ref m_startAddress is set. Panics if the archive's
/// signature is invalid.
ArchiveHandle::Node *ArchiveHandle::initNodes() const {
    auto *rawArchive = reinterpret_cast<RawArchive *>(m_startAddress);
    if (!rawArchive->isValidSignature()) {
        PANIC("Invalid archive header signature!");
    }

    return reinterpret_cast<Node *>(
            static_cast<u8 *>(m_startAddress) + parse<u32>(rawArchive->nodesOffset));
}

} // namespace Kinoko::Abstract
