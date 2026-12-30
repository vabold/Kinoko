#include "Archive.hh"

#include <cstring>

namespace Kinoko::Abstract {

/// @addr{0x80124500}
/// @brief Constructor
/// @param archiveData A span of the archive's raw data
/// @details Initializes all members based on the provided span. Panics if the archive is invalid
/// (see @ref Validate()).
ArchiveHandle::ArchiveHandle(std::span<u8> archiveData)
    : m_startAddress(Validate(archiveData)),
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
/// @details Called by the constructor once @ref m_startAddress is set.
ArchiveHandle::Node *ArchiveHandle::initNodes() const {
    auto *rawArchive = reinterpret_cast<RawArchive *>(m_startAddress);

    return reinterpret_cast<Node *>(
            static_cast<u8 *>(m_startAddress) + parse<u32>(rawArchive->nodesOffset));
}

/// @brief Checks that an archive's header, nodes, and file data all lie within the archive
/// @param archive A span of the archive's data
/// @return A pointer to the start of the archive
/// @details Panics if the archive is invalid.
void *ArchiveHandle::Validate(std::span<u8> archive) {
    if (archive.size() < sizeof(RawArchive)) {
        PANIC("Archive is truncated before its header!");
    }

    const auto *data = reinterpret_cast<RawArchive *>(archive.data());
    if (!data->isValidSignature()) {
        PANIC("Invalid archive signature!");
    }

    u64 archiveSize = archive.size();
    u64 nodesOffset = parse<u32>(data->nodesOffset);
    u64 nodesSize = parse<u32>(data->nodesSize);

    // Reading a u32 through a pointer that isn't 4-byte aligned is UB
    if (nodesOffset % alignof(Node) != 0) {
        PANIC("Node offset is not 4-byte aligned!");
    }

    if (nodesSize < sizeof(Node)) {
        PANIC("Archive is missing the root node!");
    }

    if (nodesOffset + nodesSize > archiveSize) {
        PANIC("Archive node table lies outside the archive!");
    }

    const auto *nodes = reinterpret_cast<const Node *>(archive.data() + nodesOffset);
    if (!nodes[0].isDirectory() || parse<u32>(nodes[0].directory.parent) != 0) {
        PANIC("Archive root node is invalid!");
    }

    u64 count = parse<u32>(nodes[0].directory.next);
    if (count == 0 || count * sizeof(Node) > nodesSize) {
        PANIC("Archive node count exceeds the node table!");
    }

    const char *strings = reinterpret_cast<const char *>(nodes + count);
    size_t stringsSize = nodesSize - count * sizeof(Node);

    for (u32 i = 0; i < count; ++i) {
        const Node &node = nodes[i];

        // Names must start and null-terminate inside the name table
        u32 nameOffset = node.stringOffset();
        if (nameOffset >= stringsSize ||
                !memchr(strings + nameOffset, '\0', stringsSize - nameOffset)) {
            PANIC("Archive node %u has an invalid name!", i);
        }

        if (node.isDirectory()) {
            if (i == 0) {
                continue;
            }

            // A directory's children must be after it and nested inside the parent
            u32 parent = parse<u32>(node.directory.parent);
            u32 next = parse<u32>(node.directory.next);
            if (parent >= i || !nodes[parent].isDirectory() || next <= i ||
                    next > parse<u32>(nodes[parent].directory.next)) {
                PANIC("Archive directory node %u has an invalid parent or next index!", i);
            }
        } else {
            u64 start = parse<u32>(node.file.startAddress);
            u64 length = parse<u32>(node.file.length);
            if (start + length > archiveSize) {
                PANIC("Archive file node %u lies outside the archive!", i);
            }
        }
    }

    return archive.data();
}

} // namespace Kinoko::Abstract
