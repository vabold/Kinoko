#pragma once

#include <Common.hh>

#include <abstract/Archive.hh>
#include <abstract/memory/List.hh>

namespace Kinoko {

namespace Host {

class Context;

} // namespace Host

/// @brief EGG core library
namespace EGG {

/// @brief A mounted archive (`.szs` file contents) in memory
/// @details Archives are reference counted. Mounting an archive that's already mounted returns the
/// existing instance, and the archive is destroyed when the last user unmounts it.
class Archive : Disposer {
    /// @brief Saves and restores @ref s_archiveList when switching contexts
    friend class Host::Context;

public:
    void unmount();
    [[nodiscard]] s32 convertPathToEntryId(const char *path) const;
    [[nodiscard]] void *getFileFast(s32 entryId, Abstract::ArchiveHandle::FileInfo &info) const;

    [[nodiscard]] static Archive *Mount(std::span<u8> archiveData);

private:
    EGG_NEW_DELETE_FRIEND

    Archive(std::span<u8> archiveData);
    ~Archive() override;

    [[nodiscard]] static Archive *FindArchive(void *archiveStart);
    [[nodiscard]] static u16 GetLinkOffset();

    Abstract::ArchiveHandle m_handle; ///< The handle used to look up files in the archive
    s32 m_refCount = 1;               ///< The number of users. The archive is destroyed at zero
    Abstract::Memory::MEMLink m_link; ///< This archive's link in @ref s_archiveList

    static Abstract::Memory::MEMList s_archiveList; ///< The linked list of all mounted archives
};

} // namespace EGG

} // namespace Kinoko
