#include "DvdArchive.hh"

#include <abstract/File.hh>

#include <egg/core/Decomp.hh>

namespace Kinoko::System {

/// @addr{0x80518CC0}
/// @brief Constructor
/// @details Initializes @ref m_archive, @ref m_archiveStart, and @ref m_fileStart to `nullptr`.
/// Initializes @ref m_archiveSize and @ref m_fileSize to zero. Initializes @ref m_state to
/// @ref State::Cleared.
DvdArchive::DvdArchive()
    : m_archive(nullptr),
      m_archiveStart(nullptr),
      m_archiveSize(0),
      m_fileStart(nullptr),
      m_fileSize(0),
      m_state(State::Cleared) {}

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
        if (EGG::Decomp::CheckCompressed(static_cast<u8 *>(m_fileStart))) {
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
/// @details Updates @ref m_fileStart to point to the provided `fileStart` and @ref m_fileSize to
/// the provided `fileSize`. If the file is compressed, decompresses it via @ref decompress() and
/// resets @ref m_fileStart and @ref m_fileSize without freeing the buffer. Otherwise, moves it via
/// @ref move(). Finally, mounts the archive via @ref mount().
void DvdArchive::load(void *fileStart, size_t fileSize) {
    m_fileStart = fileStart;
    m_fileSize = fileSize;
    if (EGG::Decomp::CheckCompressed(static_cast<u8 *>(m_fileStart))) {
        decompress();
        m_fileStart = nullptr;
        m_fileSize = 0;
    } else {
        move();
    }
    mount();
}

/// @addr{0x805190F0}
/// @brief Loads the file from the specified path into memory
/// @param path The path to the file to load from the game disc
/// @details Loads the file into memory and updates @ref m_fileStart and @ref m_fileSize to
/// reflect the loaded file. If successful, sets @ref m_state to @ref State::Ripped.
void DvdArchive::rip(const char *path) {
    m_fileStart = Abstract::File::Load(path, m_fileSize);
    if (m_fileSize != 0 && m_fileStart) {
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
/// @details Sets @ref m_archiveStart to @ref m_fileStart and @ref m_archiveSize to
/// @ref m_fileSize. Clears @ref m_fileStart and @ref m_fileSize. Updates @ref m_state to
/// @ref State::Decompressed.
void DvdArchive::move() {
    m_archiveStart = m_fileStart;
    m_archiveSize = m_fileSize;
    m_fileStart = nullptr;
    m_fileSize = 0;
    m_state = State::Decompressed;
}

/// @addr{0x80519508}
/// @brief Decompresses the file into memory
/// @pre Requires that the file is compressed.
/// @details Allocates memory for the decompressed file and decodes the compressed data into it.
/// Updates @ref m_state to @ref State::Decompressed.
void DvdArchive::decompress() {
    m_archiveSize = EGG::Decomp::GetExpandSize(reinterpret_cast<u8 *>(m_fileStart));
    m_archiveStart = static_cast<u8 *>(EGG::egg_alloc(m_archiveSize));
    EGG::Decomp::DecodeSZS({reinterpret_cast<u8 *>(m_fileStart), m_fileSize},
            reinterpret_cast<u8 *>(m_archiveStart));
    m_state = State::Decompressed;
}

/// @addr{0x80518DCC}
/// @brief Mounts the decompressed file as an @ref EGG::Archive
/// @pre Requires that the file has been decompressed or moved into @ref m_archiveStart.
/// @details Mounts the decompressed file to @ref m_archive and sets @ref m_state to
/// @ref State::Mounted.
void DvdArchive::mount() {
    m_archive = EGG::Archive::Mount(m_archiveStart);
    m_state = State::Mounted;
}

/// @addr{0x80519370}
/// @brief Clears the archive data from memory
/// @details Frees the memory allocated for the decompressed archive data and resets
/// @ref m_archiveStart to `nullptr` and @ref m_archiveSize to zero.
void DvdArchive::clearArchive() {
    if (!m_archiveStart) {
        return;
    }

    EGG::egg_free(static_cast<u8 *>(m_archiveStart));
    m_archiveStart = nullptr;
    m_archiveSize = 0;
}

/// @addr{0x805193C8}
/// @brief Clears the file data from memory
/// @details Frees the memory allocated for the raw file data and resets @ref m_fileStart to
/// `nullptr` and @ref m_fileSize to zero.
void DvdArchive::clearFile() {
    if (!m_fileStart) {
        return;
    }

    EGG::egg_free(static_cast<u8 *>(m_fileStart));
    m_fileStart = nullptr;
    m_fileSize = 0;
}

} // namespace Kinoko::System
