#include "MultiDvdArchive.hh"

#include <algorithm>
#include <cstring>
#include <ranges>

namespace Kinoko::System {

/// @brief The size of each sub-archive's suffix buffer, in bytes
static constexpr size_t SUFFIX_SIZE = 8;

/// @addr{0x8052A538}
/// @brief Constructor
/// @param archiveCount The number of sub-archives to manage
/// @details Allocates arrays for the sub-archives and the file starts, file sizes, suffixes, and
/// formats for each sub-archive. Each sub-archive defaults to the `.szs` suffix and
/// `Format::Double`.
MultiDvdArchive::MultiDvdArchive(u16 archiveCount)
    : m_archives(archiveCount),
      m_fileStarts(archiveCount),
      m_fileSizes(archiveCount),
      m_suffixes(archiveCount),
      m_formats(archiveCount) {
    for (size_t i = 0; i < m_archives.size(); i++) {
        m_fileStarts[i] = nullptr;
        m_fileSizes[i] = 0;
        m_suffixes[i] = static_cast<char *>(EGG::egg_alloc(SUFFIX_SIZE));
        strncpy(m_suffixes[i], SZS_EXTENSION, SUFFIX_SIZE);
        m_formats[i] = Format::Double;
    }
}

/// @addr{0x8052A6DC}
/// @brief Default destructor
MultiDvdArchive::~MultiDvdArchive() = default;

/// @addr{0x8052A760}
/// @brief Retrieves a file from the sub-archives
/// @param filename The name of the file to retrieve
/// @param size Optional output for the size of the file. Only written if the file is found.
/// @return A pointer to the file data if found, or `nullptr` otherwise
/// @details This function iterates over the sub-archives in reverse order, so that a resource which
/// is present in the course archive takes precedence over the resource present in `Common.szs`.
void *MultiDvdArchive::getFile(const char *filename, size_t *size) const {
    for (const auto &archive : std::views::reverse(m_archives)) {
        if (!archive.isLoaded()) {
            continue;
        }

        void *file = archive.getFile(filename, size);
        if (file) {
            return file;
        }
    }

    return nullptr;
}

/// @addr{0x8052A954}
/// @brief Loads and mounts each sub-archive using the provided base filename
/// @param filename The base filename of the archive, to which each sub-archive's suffix is appended
/// according to its @ref Format
void MultiDvdArchive::load(const char *filename) {
    char buffer[256];

    for (auto [i, archive] : std::views::enumerate(m_archives)) {
        switch (m_formats[i]) {
        case Format::Double:
            snprintf(buffer, sizeof(buffer), "%s%s", filename, m_suffixes[i]);
            break;
        case Format::Single:
            snprintf(buffer, sizeof(buffer), "%s", filename);
            break;
        case Format::None:
            break;
        default:
            continue;
        }

        if (m_formats[i] == Format::None) {
            archive.load(m_fileStarts[i], m_fileSizes[i]);
        } else {
            archive.load(buffer);
        }
    }
}

/// @addr{0x8052AB6C}
/// @brief Loads each sub-archive's raw file data into memory using the provided base filename
/// @param filename The base filename of the archive, to which each sub-archive's suffix is appended
/// according to its @ref Format
void MultiDvdArchive::rip(const char *filename) {
    char buffer[256];

    for (auto [i, archive] : std::views::enumerate(m_archives)) {
        switch (m_formats[i]) {
        case Format::Double:
            snprintf(buffer, sizeof(buffer), "%s%s", filename, m_suffixes[i]);
            break;
        case Format::Single:
            snprintf(buffer, sizeof(buffer), "%s", filename);
            break;
        case Format::None:
            break;
        default:
            continue;
        }
        archive.rip(buffer);
    }
}

/// @addr{0x8052AC40}
/// @brief Clears all archives and their file data from memory
/// @details Calls @ref DvdArchive::clear() for each sub-archive.
void MultiDvdArchive::clear() {
    for (auto &archive : m_archives) {
        archive.clear();
    }
}

/// @addr{0x8052AA88}
/// @brief Unmounts all sub-archives and clears all associated data from memory
/// @details Calls @ref DvdArchive::unmount() for each sub-archive.
void MultiDvdArchive::unmount() {
    for (auto &archive : m_archives) {
        archive.unmount();
    }
}

/// @addr{0x8052A800}
/// @brief Checks if any of the sub-archives are loaded
/// @return `true` if at least one sub-archive is loaded, `false` otherwise
bool MultiDvdArchive::isLoaded() const {
    return std::ranges::any_of(m_archives, [](const auto &archive) { return archive.isLoaded(); });
}

/// @addr{0x8052AE08}
/// @brief Returns the number of sub-archives that have been ripped
/// @return The count of ripped sub-archives
u16 MultiDvdArchive::rippedArchiveCount() const {
    return std::ranges::count_if(m_archives,
            [](const auto &archive) { return archive.isRipped(); });
}

} // namespace Kinoko::System
