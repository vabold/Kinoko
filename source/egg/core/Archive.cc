#include "Archive.hh"

namespace Kinoko::EGG {

/// @addr{0x8020FA38}
/// @brief Decrements the reference count, and destroys the archive when it reaches zero
void Archive::unmount() {
    if (--m_refCount <= 0) {
        egg_delete(this);
    }
}

/// @addr{0x8020FA78}
/// @brief Gets the entry ID of a file or directory in the archive
/// @param path The path within the archive
/// @return The entry ID, or -1 if the path doesn't exist
s32 Archive::convertPathToEntryId(const char *path) const {
    return m_handle.convertPathToEntryId(path);
}

/// @addr{0x8020FA80}
/// @brief Gets a file in the archive by its entry ID
/// @param entryId The file's entry ID, from @ref convertPathToEntryId()
/// @param info Set to the file's offset and length
/// @return A pointer to the file's data inside the archive, or `nullptr` if the file entry could
/// not be found
void *Archive::getFileFast(s32 entryId, Abstract::ArchiveHandle::FileInfo &info) const {
    if (!m_handle.open(entryId, info)) {
        return nullptr;
    }

    return m_handle.getFileAddress(info);
}

/// @addr{0x8020F768}
/// @brief Mounts an archive, or increments its reference count if it's already mounted
/// @param archiveData A span of the archive's data
/// @return The archive, whether it's new or already existed
Archive *Archive::Mount(std::span<u8> archiveData) {
    Archive *archive = FindArchive(archiveData.data());

    if (!archive) {
        // Create a new archive and add it to the list
        archive = EGG::egg_new<Archive>(archiveData);
        s_archiveList.append(archive);
    } else {
        // It already exists, increase the reference count
        archive->m_refCount++;
    }

    return archive;
}

/// @addr{Inlined in 0x8020F768}
/// @brief Constructor
/// @param archiveData A span of the archive's raw data
Archive::Archive(std::span<u8> archiveData) : m_handle(archiveData) {}

/// @addr{0x8020F6EC}
/// @brief Destructor
/// @details Removes the archive from @ref s_archiveList. Called by @ref unmount() when the
/// reference count reaches zero.
Archive::~Archive() {
    s_archiveList.remove(this);
}

/// @addr{Inlined in 0x8020F768}
/// @brief Finds a mounted archive by its address
/// @param archiveStart The address of the archive's data
/// @return The archive, or `nullptr` if it isn't mounted
Archive *Archive::FindArchive(void *archiveStart) {
    ASSERT(archiveStart);

    auto *iter = reinterpret_cast<Archive *>(s_archiveList.getFirst());

    while (iter && iter->m_handle.startAddress() != archiveStart) {
        iter = reinterpret_cast<Archive *>(s_archiveList.getNext(iter));
    }

    return iter;
}

/// @brief Gets the offset of @ref m_link within the class
/// @return The offset in bytes
/// @details `offsetof` isn't guaranteed to work on classes that aren't standard-layout, and
/// Archive has a virtual destructor. Instead of hardcoding an offset, we derive it ourselves.
u16 Archive::GetLinkOffset() {
    auto offset = reinterpret_cast<uintptr_t>(&static_cast<Archive *>(nullptr)->m_link);
    return static_cast<u16>(offset);
}

Abstract::Memory::MEMList Archive::s_archiveList =
        Abstract::Memory::MEMList(Archive::GetLinkOffset());

} // namespace Kinoko::EGG
