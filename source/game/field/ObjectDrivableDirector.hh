#pragma once

#include <Types.hh>

#include "game/field/CollisionInfo.hh"
#include "game/field/KCollisionTypes.hh"

namespace Kinoko {

namespace Host {

class Context;

} // namespace Host

namespace System {

class MapdataGeoObj;

} // namespace System

namespace Field {

class ObjectDrivable;
class ObjectObakeManager;

/// @brief Singleton that manages all @ref ObjectDrivable instances and their collision interactions
/// @details Distinguishes between objects that require per-frame calculations and those that do
/// not. Exposes multiple interfaces to perform collision queries similar to that of @ref
/// CourseColMgr, which call into each object's respective virtual collision check method.
/// Separately owns the @ref ObjectObakeManager, which manages SNES Ghost Valley 2 blocks and
/// spatial indexing for those blocks.
class ObjectDrivableDirector : EGG::Disposer {
    friend class Host::Context;

public:
    void init();
    void calc();

    void addObject(ObjectDrivable *obj);
    void createObakeManager(const System::MapdataGeoObj &params);

    /// @beginPublicColCheckFuncs

    [[nodiscard]] bool checkSpherePartial(f32 radius, const EGG::Vector3f &pos,
            const EGG::Vector3f &prevPos, KCLTypeMask mask, CollisionInfoPartial *info,
            KCLTypeMask *maskOut, u32 timeOffset);
    [[nodiscard]] bool checkSpherePartialPush(f32 radius, const EGG::Vector3f &pos,
            const EGG::Vector3f &prevPos, KCLTypeMask mask, CollisionInfoPartial *info,
            KCLTypeMask *maskOut, u32 timeOffset);
    [[nodiscard]] bool checkSphereFull(f32 radius, const EGG::Vector3f &pos,
            const EGG::Vector3f &prevPos, KCLTypeMask mask, CollisionInfo *info,
            KCLTypeMask *maskOut, u32 timeOffset);
    [[nodiscard]] bool checkSphereFullPush(f32 radius, const EGG::Vector3f &pos,
            const EGG::Vector3f &prevPos, KCLTypeMask mask, CollisionInfo *info,
            KCLTypeMask *maskOut, u32 timeOffset);

    [[nodiscard]] bool checkSphereCachedPartial(f32 radius, const EGG::Vector3f &pos,
            const EGG::Vector3f &prevPos, KCLTypeMask mask, CollisionInfoPartial *info,
            KCLTypeMask *maskOut, u32 timeOffset);
    [[nodiscard]] bool checkSphereCachedPartialPush(f32 radius, const EGG::Vector3f &pos,
            const EGG::Vector3f &prevPos, KCLTypeMask mask, CollisionInfoPartial *info,
            KCLTypeMask *maskOut, u32 timeOffset);
    [[nodiscard]] bool checkSphereCachedFullPush(f32 radius, const EGG::Vector3f &pos,
            const EGG::Vector3f &prevPos, KCLTypeMask mask, CollisionInfo *info,
            KCLTypeMask *maskOut, u32 timeOffset);

    void colNarScLocal(f32 radius, const EGG::Vector3f &pos, KCLTypeMask mask, u32 timeOffset);

    /// @endPublicColCheckFuncs

    /// @beginGetters

    /// @brief Gets all drivable objects registered to the director
    /// @return Const ref to the list of all drivable objects, @ref m_objects
    [[nodiscard]] const fixed_vector<ObjectDrivable *> &objects() const {
        return m_objects;
    }

    /// @brief Gets the SNES Ghost Valley 2 block manager object
    /// @return A pointer to the @ref ObjectObakeManager instance, @ref m_obakeManager
    [[nodiscard]] ObjectObakeManager *obakeManager() const {
        return m_obakeManager;
    }

    /// @brief Checks whether any drivable objects require per-frame calculations
    /// @return `true` if @ref m_calcObjects is non-empty, `false` otherwise
    [[nodiscard]] bool hasCalcObjects() const {
        return !m_calcObjects.empty();
    }

    /// @endGetters

    /// @beginSingletonFuncs

    static ObjectDrivableDirector *CreateInstance();
    static void DestroyInstance();

    /// @brief Returns the singleton instance of the @ref ObjectDrivableDirector
    /// @return A pointer to the singleton instance of the @ref ObjectDrivableDirector
    [[nodiscard]] static ObjectDrivableDirector *Instance() {
        return s_instance;
    }

    /// @endSingletonFuncs

private:
    EGG_NEW_DELETE_FRIEND

    ObjectDrivableDirector();
    ~ObjectDrivableDirector() override;

    /// @brief Function pointer type for an @ref ObjectDrivable sphere collision check
    /// @tparam T The collision info object type, either @ref CollisionInfo or @ref
    /// CollisionInfoPartial
    template <typename T>
    using DrivableCheckFunc = bool (ObjectDrivable::*)(f32 radius, const EGG::Vector3f &pos,
            const EGG::Vector3f &prevPos, KCLTypeMask mask, T *info, KCLTypeMask *maskOut,
            u32 timeOffset);

    /// @beginPrivateColCheckFuncs

    template <typename T>
        requires std::is_same_v<T, CollisionInfo> || std::is_same_v<T, CollisionInfoPartial>
    [[nodiscard]] bool checkSphereImpl(f32 radius, const EGG::Vector3f &pos,
            const EGG::Vector3f &prevPos, KCLTypeMask mask, T *info, KCLTypeMask *maskOut,
            u32 timeOffset, DrivableCheckFunc<T> checkFunc);

    template <typename T>
        requires std::is_same_v<T, CollisionInfo> || std::is_same_v<T, CollisionInfoPartial>
    [[nodiscard]] bool checkSphereCachedImpl(f32 radius, const EGG::Vector3f &pos,
            const EGG::Vector3f &prevPos, KCLTypeMask mask, T *info, KCLTypeMask *maskOut,
            u32 timeOffset, DrivableCheckFunc<T> cachedCheckFunc, DrivableCheckFunc<T> checkFunc);

    /// @endPrivateColCheckFuncs

    fixed_vector<ObjectDrivable *> m_objects;     ///< All drivable objects live here
    fixed_vector<ObjectDrivable *> m_calcObjects; ///< Objects needing @ref calc() live here too
    ObjectObakeManager *m_obakeManager;           ///< Manages rGV2 blocks and spatial indexing

    static constexpr size_t MAX_OBJECTS = 400; ///< Maximum number of objects in the vectors

    /// @addr{0x809C4310}
    /// @brief The pointer to the singleton instance of the class
    static ObjectDrivableDirector *s_instance;
};

} // namespace Field

} // namespace Kinoko
