#pragma once

#include "game/field/ObjectFlowTable.hh"
#include "game/field/ObjectHitTable.hh"

#include <egg/math/Vector.hh>

#include <span>

namespace Kinoko {

namespace Host {

class Context;

} // namespace Host

namespace Kart {

class KartObject;

} // namespace Kart

namespace System {

class MapdataGeoObj;

} // namespace System

namespace Field {

class ObjectBase;
class ObjectCollidable;
class ObjectCollisionConvexHull;
class ObjectPsea;

/// @brief Singleton class that manages collidable objects and their interactions
/// @details Distinguishes between objects that require per-frame calculations and those that do
/// not. Also manages collision detection between karts and objects. This class is separate from the
/// @ref ObjectDrivableDirector, which manages objects that can be driven by karts because those
/// objects may implement their own collision logic beyond a simple GJK collision check.
class ObjectDirector : EGG::Disposer {
    friend class Host::Context;

public:
    void init();
    void calc();

    void addObject(ObjectCollidable *obj);
    void addObjectNoImpl(ObjectBase *obj);
    void addManagedObject(ObjectCollidable *obj);

    size_t checkKartObjectCollision(Kart::KartObject *kartObj,
            ObjectCollisionConvexHull *convexHull);

    [[nodiscard]] f32 distAboveRisingWater(f32 posY) const;
    [[nodiscard]] f32 risingWaterKillPlaneHeight() const;

    /// @beginGetters

    /// @brief Gets the @ref ObjectFlowTable for the objects
    /// @return Const ref to the @ref ObjectFlowTable for the objects, @ref m_flowTable
    [[nodiscard]] const ObjectFlowTable &flowTable() const {
        return m_flowTable;
    }

    /// @brief Gets the @ref ObjectHitTable for the kart objects
    /// @return Const ref to the @ref ObjectHitTable for the kart objects, @ref m_hitTableKart
    [[nodiscard]] const ObjectHitTable &hitTableKart() const {
        return m_hitTableKart;
    }

    /// @brief Gets the object at the specified collision index
    /// @param idx The index of the collision to retrieve the object for
    /// @return Const pointer to the @ref ObjectCollidable at the specified collision index in @ref
    /// m_collidingObjects
    /// @pre Assumes that @ref checkKartObjectCollision() has been called and returned a number of
    /// collisions greater than the specified index
    [[nodiscard]] const ObjectCollidable *collidingObject(size_t idx) const {
        ASSERT(idx < m_collidingObjects.size());
        return m_collidingObjects[idx];
    }

    /// @brief Gets the reaction at the specified collision index
    /// @param idx The index of the collision to retrieve the reaction for
    /// @return The @ref Kart::Reaction at the specified collision index in @ref m_reactions
    /// @pre Assumes that @ref checkKartObjectCollision() has been called and returned a number of
    /// collisions greater than the specified index
    [[nodiscard]] Kart::Reaction reaction(size_t idx) const {
        ASSERT(idx < m_reactions.size());
        return m_reactions[idx];
    }

    /// @brief Gets the hit depth at the specified collision index
    /// @param idx The index of the collision to retrieve the hit depth for
    /// @return Const reference to the hit depth vector at the specified collision index in @ref
    /// m_hitDepths
    /// @pre Assumes that @ref checkKartObjectCollision() has been called and returned a number of
    /// collisions greater than the specified index
    [[nodiscard]] const EGG::Vector3f &hitDepth(size_t idx) const {
        ASSERT(idx < m_hitDepths.size());
        return m_hitDepths[idx];
    }

    /// @brief Gets all objects registered to the director
    /// @return Const ref to the list of all objects, @ref m_objects
    [[nodiscard]] const fixed_vector<ObjectBase *> &objects() const {
        return m_objects;
    }

    /// @brief Gets the objects that are meant to be accessed directly by other objects
    /// @return A read-only view of the managed object pointers, @ref m_managedObjects
    [[nodiscard]] std::span<ObjectCollidable *const> managedObjects() const {
        return {m_managedObjects.begin(), m_managedObjects.size()};
    }

    /// @brief Exposes the rising water object, so that @ref Kart::KartMove::calcRisingWater can
    /// know if it should run or not
    /// @return A pointer to the rising water object, @ref m_psea
    [[nodiscard]] ObjectPsea *psea() const {
        return m_psea;
    }

    /// @endGetters

    /// @beginSetters

    /// @brief Sets the @ref ObjectPsea instance to expose in the director
    /// @param psea A pointer to the @ref ObjectPsea instance to set
    void setPsea(ObjectPsea *psea) {
        m_psea = psea;
    }

    /// @endSetters

    /// @brief Gets the maximum pitch angle of @ref ObjectWanwan based on the current stage
    /// @return The maximum pitch angle of @ref ObjectWanwan
    /// @see s_wanwanMaxPitch
    [[nodiscard]] static f32 WanwanMaxPitch() {
        return s_wanwanMaxPitch;
    }

    /// @beginSingletonFuncs

    static ObjectDirector *CreateInstance();
    static void DestroyInstance();

    /// @brief Returns the singleton instance of the @ref ObjectDirector
    /// @return A pointer to the singleton instance of the @ref ObjectDirector
    [[nodiscard]] static ObjectDirector *Instance() {
        return s_instance;
    }

    /// @endSingletonFuncs

private:
    EGG_NEW_DELETE_FRIEND

    ObjectDirector();
    ~ObjectDirector() override;

    void createObjects();
    [[nodiscard]] ObjectBase *createObject(const System::MapdataGeoObj &params);

    const ObjectFlowTable m_flowTable;         ///< Maps each object to its @ref SObjectCollisionSet
    const ObjectHitTable m_hitTableKart;       ///< Defines player interactions with objects
    const ObjectHitTable m_hitTableKartObject; ///< Defines object interactions with players

    fixed_vector<ObjectBase *> m_objects;          ///< All objects live here
    fixed_vector<ObjectBase *> m_calcObjects;      ///< Objects needing @ref calc() live here too
    fixed_vector<ObjectBase *> m_collisionObjects; ///< Objects having collision live here too

    /// @brief The maximum number of objects the director can hold
    static constexpr size_t MAX_UNIT_COUNT = 200;

    /// @brief Objects we are currently colliding with
    std::array<ObjectCollidable *, MAX_UNIT_COUNT> m_collidingObjects;

    /// @brief For each colliding object, the depth of the collision
    std::array<EGG::Vector3f, MAX_UNIT_COUNT> m_hitDepths;

    /// @brief For each colliding object, the reaction that should be applied to the kart
    std::array<Kart::Reaction, MAX_UNIT_COUNT> m_reactions;

    /// @brief Pointer to the rising water object (like on GCN Peach Beach) if present
    ObjectPsea *m_psea;

    /// @brief Array of objects that are meant to be accessed directly by other objects
    fixed_vector<ObjectCollidable *> m_managedObjects;

    /// @addr{0x808C70E8}
    /// @brief The maximum pitch angle of the Chain Chomp's head when it is moving
    /// @desync @ref ObjectDirector::s_wanwanMaxPitch is used to describe the maximum pitch of the
    /// Chain Chomp. In the base game, this value is statically initialized to -30.0f and is only
    /// overwritten if you load GCN Mario Circuit, at which point it is changed to -20.0f. If you
    /// then load into Mario Circuit Wii, it will continue to be set to the overwritten value of
    /// -20.0f. This means that the Chain Chomp's behavior will desync if GCN Mario Circuit is
    /// loaded before playing Mario Circuit Wii. To compensate for this, we always set the max pitch
    /// in @ref ObjectDirector::createObjects().
    static f32 s_wanwanMaxPitch;

    static constexpr size_t MAX_MANAGED_OBJECTS = 60; ///< Maximum number of managed objects

    /// @addr{0x809C4330}
    /// @brief The pointer to the singleton instance of the class
    static ObjectDirector *s_instance;
};

} // namespace Field

} // namespace Kinoko
