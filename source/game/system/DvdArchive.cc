#include "DvdArchive.hh"

#include <abstract/File.hh>

#include <egg/core/Decomp.hh>

namespace Kinoko::System {

/// @addr{0x80518CC0}
/// @brief Constructor
/// @details Initializes @ref m_archive to `nullptr`. Initializes @ref m_state to @ref
/// State::Cleared.
DvdArchive::DvdArchive() : m_archive(nullptr), m_state(State::Cleared) {}

/// @addr{0x80518CF4}
/// @brief Destructor that unmounts the archive and clears all associated data from memory
DvdArchive::~DvdArchive() {
    unmount();
}

/// @addr{0x80519420}
/// @brief Retrieves a file from the mounted archive
/// @param filename The name of the file to retrieve
/// @param size Optional output for the size of the file. Only written if the file is found.
/// @return A pointer to the file data, or `nullptr` if the file is not found or the archive is not
/// mounted
void *DvdArchive::getFile(const char *filename, size_t *size) const {
    if (m_state != State::Mounted) {
        return nullptr;
    }

    char buffer[256];
    if (filename[0] == '/') {
        snprintf(buffer, sizeof(buffer), "%s", filename);
    } else {
        snprintf(buffer, sizeof(buffer), "/%s", filename);
    }
    buffer[sizeof(buffer) - 1] = '\0';

    Abstract::ArchiveHandle::FileInfo fileInfo{0, 0};
    s32 entryId = m_archive->convertPathToEntryId(buffer);
    if (entryId == -1) {
        return nullptr;
    }

    void *file = m_archive->getFileFast(entryId, fileInfo);
    if (file && size) {
        *size = fileInfo.length;
    }

    return file;
}

/// @addr{0x80518E10}
/// @brief Loads, decompresses, and mounts the archive at the provided path
/// @param path The path to the archive file
/// @details If the archive is cleared, loads the file into memory via @ref rip(). If the file was
/// loaded successfully, it is decompressed via @ref decompress() and the raw file data is freed, or
/// if it is uncompressed, it is moved via @ref move(). Finally, mounts the archive via
/// @ref mount().
void DvdArchive::load(const char *path) {
    if (m_state == State::Cleared) {
        rip(path);
    }

    if (m_state == State::Ripped) {
        if (EGG::Decomp::CheckCompressed(m_fileData)) {
            decompress();
            clearFile();
        } else {
            move();
        }
        mount();
    }
}

/// @addr{0x80518FBC}
/// @brief Loads the archive from the provided memory buffer
/// @param fileStart Pointer to the start of the file data in memory
/// @param fileSize Size of the file data in memory
/// @details Updates @ref m_fileData to capture the provided `fileStart` buffer of size `fileSize`.
/// If the file is compressed, decompresses it via @ref decompress() and resets @ref m_fileData.
/// Otherwise, moves it via @ref move(). Finally, mounts the archive via @ref mount().
void DvdArchive::load(void *fileStart, size_t fileSize) {
    m_fileData = std::span<u8>(static_cast<u8 *>(fileStart), fileSize);
    if (EGG::Decomp::CheckCompressed(m_fileData)) {
        decompress();
        m_fileData = {};
    } else {
        move();
    }
    mount();
}

/// @addr{0x805190F0}
/// @brief Loads the file from the specified path into memory
/// @param path The path to the file to load from the game disc
/// @details Loads the file into memory and updates @ref m_fileData to reflect the loaded file. If
/// successful, sets @ref m_state to @ref State::Ripped.
void DvdArchive::rip(const char *path) {
    size_t fileSize;
    u8 *file = Abstract::File::Load(path, fileSize);
    m_fileData = std::span<u8>(file, fileSize);
    if (file && fileSize != 0) {
        m_state = State::Ripped;
    }
}

/// @addr{0x80519240}
/// @brief Clears the archive and file data from memory
void DvdArchive::clear() {
    clearArchive();
    clearFile();
}

/// @addr{0x805192CC}
/// @brief Unmounts the archive and clears all associated data from memory
/// @details If the archive is mounted, it will be unmounted first. Then, all archive and file
/// data will be cleared from memory, and @ref m_state will be set to @ref State::Cleared.
void DvdArchive::unmount() {
    if (m_state == State::Mounted) {
        m_archive->unmount();
    }
    clear();
    m_state = State::Cleared;
}

/// @addr{0x805195A4}
/// @brief Sets the archive pointer to the file pointer
/// @pre Requires that the raw file is uncompressed.
/// @details Sets @ref m_archiveData to @ref m_fileData and resets @ref m_fileData. Updates @ref
/// m_state to @ref State::Decompressed.
void DvdArchive::move() {
    m_archiveData = m_fileData;
    m_fileData = {};
    m_state = State::Decompressed;
}

/// @addr{0x80519508}
/// @brief Decompresses the file into memory
/// @pre Requires that the file is compressed.
/// @details Allocates memory for the decompressed file and decodes the compressed data into it.
/// Updates @ref m_state to @ref State::Decompressed.
void DvdArchive::decompress() {
    s32 expandSize = EGG::Decomp::GetExpandSize(m_fileData);
    if (expandSize <= 0) {
        PANIC("Invalid decompressed archive size: %d", expandSize);
    }

    u8 *archive = static_cast<u8 *>(EGG::egg_alloc(expandSize));
    if (!archive) {
        PANIC("Failed to allocate %d bytes for the decompressed archive!", expandSize);
    }

    m_archiveData = std::span<u8>(archive, static_cast<size_t>(expandSize));
    EGG::Decomp::DecodeSZS(m_fileData, m_archiveData);
    m_state = State::Decompressed;
}

/// @addr{0x80518DCC}
/// @brief Mounts the decompressed file as an @ref EGG::Archive
/// @pre Requires that the file has been decompressed or moved into @ref m_archiveData.
/// @details Mounts the decompressed file to @ref m_archive and sets @ref m_state to
/// @ref State::Mounted.
void DvdArchive::mount() {
    m_archive = EGG::Archive::Mount(m_archiveData);
    m_state = State::Mounted;
}

/// @addr{0x80519370}
/// @brief Clears the archive data from memory
/// @details Frees the memory allocated for the decompressed archive data and resets
/// @ref m_archiveData.
void DvdArchive::clearArchive() {
    EGG::egg_free(m_archiveData.data());
    m_archiveData = {};
}

/// @addr{0x805193C8}
/// @brief Clears the file data from memory
/// @details Frees the memory allocated for the raw file data and resets @ref m_fileData.
void DvdArchive::clearFile() {
    EGG::egg_free(m_fileData.data());
    m_fileData = {};
}

} // namespace Kinoko::System
