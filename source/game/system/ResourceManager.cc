#include "ResourceManager.hh"

namespace Kinoko::System {

/// @brief The default archive path for each @ref ArchiveId
/// @details The course archive has no default, since it is loaded via @ref
/// ResourceManager::load(Course).
static const char *const RESOURCE_PATHS[] = {
        "/Race/Common",
        nullptr,
};

/// @addr{0x805411FC}
/// @brief Retrieves a file from the specified archive
/// @param filename The name of the file to retrieve
/// @param size Out parameter that will be set to the size of the file
/// @param id The @ref ArchiveId of the archive to retrieve the file from
/// @return A pointer to the file's contents, or `nullptr` if the archive isn't loaded or the file
/// isn't found
void *ResourceManager::getFile(const char *filename, size_t *size, ArchiveId id) const {
    s32 idx = static_cast<s32>(id);
    return m_archives[idx]->isLoaded() ? m_archives[idx]->getFile(filename, size) : nullptr;
}

/// @addr{0x805414A8}
/// @brief Retrieves the `BSP` file for the specified vehicle from the common archive
/// @param vehicle The vehicle whose `BSP` file is to be retrieved
/// @param size Out parameter that will be set to the size of the file
/// @return A pointer to the `BSP` file's contents, or `nullptr` if the common archive isn't loaded
/// or the file isn't found
/// @pre `vehicle` must be a valid vehicle
void *ResourceManager::getBsp(Vehicle vehicle, size_t *size) const {
    char buffer[32];

    const char *name = GetVehicleName(vehicle);
    ASSERT(name);
    snprintf(buffer, sizeof(buffer), "/bsp/%s.bsp", name);

    return m_archives[0]->isLoaded() ? m_archives[0]->getFile(buffer, size) : nullptr;
}

/// @addr{0x80540450}
/// @brief Loads the archive at the specified index, if it isn't already loaded
/// @param idx The index of the archive to load
/// @param filename The filename of the archive to load, or `nullptr` to use the default path
/// @return A pointer to the archive at the specified index
/// @pre `idx` must not be the course archive, which is loaded via @ref load(Course)
MultiDvdArchive *ResourceManager::load(s32 idx, const char *filename) {
    // Course has a dedicated load function, so we do not want it here
    ASSERT(idx != 1);

    if (!filename) {
        filename = RESOURCE_PATHS[idx];
    }

    if (!m_archives[idx]->isLoaded() && filename) {
        m_archives[idx]->load(filename);
    }

    return m_archives[idx];
}

/// @addr{0x80540760}
/// @brief Loads the archive for the specified course
/// @param courseId The course whose archive is to be loaded
/// @return A pointer to the course archive
MultiDvdArchive *ResourceManager::load(Course courseId) {
    char buffer[256];
    snprintf(buffer, sizeof(buffer), "Race/Course/%s", COURSE_NAMES[static_cast<s32>(courseId)]);
    m_archives[1]->load(buffer);
    return m_archives[1];
}

/// @addr{0x805411E4}
/// @brief Unmounts the specified archive
/// @param archive The archive to unmount
/// @details Simply calls @ref MultiDvdArchive::unmount() on `archive`.
void ResourceManager::unmount(MultiDvdArchive *archive) {
    archive->unmount();
}

/// @addr{0x8053FC4C}
/// @brief Creates the singleton instance of the @ref ResourceManager
/// @return A pointer to the newly created @ref ResourceManager instance
/// @pre The singleton instance of the @ref ResourceManager must not already exist
ResourceManager *ResourceManager::CreateInstance() {
    ASSERT(!s_instance);
    s_instance = EGG::egg_new<ResourceManager>();
    return s_instance;
}

/// @addr{0x8053FC9C}
/// @brief Destroys the singleton instance of the @ref ResourceManager
/// @pre The singleton instance of the @ref ResourceManager must already exist
void ResourceManager::DestroyInstance() {
    ASSERT(s_instance);
    auto *instance = s_instance;
    s_instance = nullptr;
    EGG::egg_delete(instance);
}

/// @addr{0x8053FCEC}
/// @brief Private constructor that creates an archive for each @ref ArchiveId
ResourceManager::ResourceManager() {
    m_archives = static_cast<MultiDvdArchive **>(
            EGG::egg_alloc(ARCHIVE_COUNT * sizeof(MultiDvdArchive *)));
    for (u8 i = 0; i < ARCHIVE_COUNT; i++) {
        m_archives[i] = Create(i);
    }
}

/// @addr{0x8053FF1C}
/// @brief Private virtual destructor
/// @details Deletes each archive, then frees @ref m_archives.
ResourceManager::~ResourceManager() {
    if (s_instance) {
        s_instance = nullptr;
        WARN("ResourceManager instance not explicitly handled!");
    }

    for (size_t i = 0; i < ARCHIVE_COUNT; ++i) {
        EGG::egg_delete(m_archives[i]);
    }

    EGG::egg_free(m_archives);
}

/// @addr{Inlined in 0x8053FCEC}
/// @brief Creates the archive for the specified index
/// @param i The index of the archive to create
/// @return A pointer to the newly created @ref MultiDvdArchive
/// @details In the base game, this switch creates a different derived class depending on the
/// type of archive. Kinoko doesn't need that distinction, so every archive is a plain
/// @ref MultiDvdArchive.
MultiDvdArchive *ResourceManager::Create(u8 i) {
    switch (i) {
    default:
        return EGG::egg_new<MultiDvdArchive>();
    }
}

ResourceManager *ResourceManager::s_instance = nullptr;

} // namespace Kinoko::System
