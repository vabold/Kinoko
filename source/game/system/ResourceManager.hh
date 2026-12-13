#pragma once

#include "game/system/MultiDvdArchive.hh"

namespace Kinoko {

namespace Host {

class Context;

} // namespace Host

namespace System {

/// @brief Unique identifiers for the archives loaded by @ref ResourceManager
enum class ArchiveId {
    Core = 0,   ///< The common archive, `Race/Common.szs`
    Course = 1, ///< The archive for the current course
};

/// @brief Highest level abstraction for archive management and subsequent file retrieval
/// @details ResourceManager is responsible for loading and unloading archives. For example, it is
/// used by @ref Field::CourseColMgr to load the KCL collision file from a particular course
/// archive.
class ResourceManager : EGG::Disposer {
    /// @brief Grants access to the singleton so a @ref Host::Context can restore the instance's
    /// state on context switch
    friend class Host::Context;

public:
    [[nodiscard]] void *getFile(const char *filename, size_t *size, ArchiveId id) const;
    [[nodiscard]] void *getBsp(Vehicle vehicle, size_t *size) const;
    [[nodiscard]] MultiDvdArchive *load(Course courseId);
    [[nodiscard]] MultiDvdArchive *load(s32 idx, const char *filename);
    void unmount(MultiDvdArchive *archive);

    /// @addr{0x805419EC}
    /// @brief Gets the name of the specified vehicle
    /// @param vehicle The vehicle whose name is to be retrieved
    /// @return The name of the vehicle, or `nullptr` if the vehicle is invalid
    [[nodiscard]] static const char *GetVehicleName(Vehicle vehicle) {
        return vehicle < Vehicle::Max ? VEHICLE_NAMES[static_cast<u8>(vehicle)] : nullptr;
    }

    /// @beginSingletonFuncs

    static ResourceManager *CreateInstance();
    static void DestroyInstance();

    /// @brief Returns the singleton instance of the @ref ResourceManager
    /// @return A pointer to the singleton instance of the @ref ResourceManager
    [[nodiscard]] static ResourceManager *Instance() {
        return s_instance;
    }

    /// @endSingletonFuncs

private:
    EGG_NEW_DELETE_FRIEND

    ResourceManager();
    ~ResourceManager() override;

    [[nodiscard]] static MultiDvdArchive *Create(u8 i);

    MultiDvdArchive **m_archives; ///< One archive for each @ref ArchiveId

    /// @brief The number of archives managed by the @ref ResourceManager
    static constexpr size_t ARCHIVE_COUNT = 2;

    /// @addr{0x809BD738}
    /// @brief The singleton instance of the @ref ResourceManager
    static ResourceManager *s_instance;
};

} // namespace System

} // namespace Kinoko
