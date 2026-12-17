#pragma once

#include <Types.hh>

#include "game/kart/KartParam.hh"

#include "game/field/KCollisionTypes.hh"

#include <egg/math/Matrix.hh>

#include <array>

/// @brief Pertains to kart-related functionality
namespace Kinoko::Kart {

/// @brief Information about the current collision and its properties
/// @see KCollisionTypes.hh
struct CollisionData {
    EGG::Vector3f tangentOff;      ///< The offset to move the kart by to resolve the collision
    EGG::Vector3f floorNrm;        ///< The normal of the colliding floor KCL
    EGG::Vector3f wallNrm;         ///< The normal of the colliding wall KCL
    EGG::Vector3f noBounceWallNrm; ///< The normal of the colliding soft wall KCL
    EGG::Vector3f vel;             ///< Velocity at the time of collision
    EGG::Vector3f relPos;   ///< Position of the colliding hitbox relative to the kart's position
    EGG::Vector3f movement; ///< Displacement from a wall collision applied to the kart's body
    EGG::Vector3f roadVelocity; ///< Velocity of moving road KCL (e.g. from @ref Field::ObjectBelt)
    f32 speedFactor;            ///< Speed multiplier based on the floor KCL type (e.g. offroad)
    f32 rotFactor;              ///< Rotation multiplier based on the floor KCL type (e.g. offroad)
    Field::KCLTypeMask closestFloorFlags; ///< Type mask of the floor's @ref Field::KColType
    u32 closestFloorSettings;             ///< The colliding floor KCL flag's "variant"
    Field::KColType closestWallFlags;     ///< The colliding wall KCL flag's @ref Field::KColType
    u32 closestWallSettings;              ///< The colliding wall KCL flag's "variant"
    s32 intensity;                        ///< The KCL flag's "wheel depth"
    f32 colPerpendicularity; ///< Dot product to measure how much two colliding wall normals diverge

    bool bFloor; ///< Set if colliding with KCL which satisfies @ref Field::KCLMask::FLOOR
    bool bWall;  ///< Set if colliding with KCL which satisfies @ref Field::KCLMask::WALL
    /// @brief Set if colliding with KCL which satisfies @ref Field::KCLMask::ANY_INVISIBLE_WALL
    bool bInvisibleWall;
    bool bTrickable;             ///< Set if the colliding KCL is trickable
    bool bMovingWaterMomentum;   ///< Player will maintain speed for a bit after leaving KCL
    bool bWall3;                 ///< Set if colliding with @ref Field::KColType::Wall2
    bool bInvisibleWallOnly;     ///< Set if only colliding with @ref Field::KColType::InvisibleWall
    bool bMovingWaterDecaySpeed; ///< Player speed will drop if not in mushroom
    bool bSoftWall;              ///< Set if the colliding KCL is a soft wall
    bool bMovingWaterStickyRoad; ///< KC pipe vertical water section
    bool bMovingWaterDisableAccel; ///< KC last turn prevents mini-turbo acceleration
    bool bHasRoadVel; ///< Set if colliding with moving road KCL (e.g. from @ref Field::ObjectBelt)
    bool bWallAtLeftCloser;  ///< Set if the wall collision on the left side of the kart is closer
    bool bWallAtRightCloser; ///< Set if the wall collision on the right side of the kart is closer
    bool bMovingWaterVertical; ///< KC last turn vertical water

    void reset();
};

/// @brief Represents a hitbox for the kart body or a wheel
/// @details A hitbox's position information is directly used in the KCL collision check functions.
/// Every frame, updates the state of the hitbox's position relative to the kart's position and
/// orientation and computes the effective world position.
class Hitbox {
public:
    Hitbox();
    ~Hitbox();

    void calc(f32 totalScale, f32 sinkDepth, const EGG::Vector3f &scale, const EGG::Quatf &rot,
            const EGG::Vector3f &pos);

    void reset();

    /// @beginSetters

    /// @brief Sets the radius of the hitbox's sphere
    /// @param radius The radius to set
    void setRadius(f32 radius) {
        m_radius = radius;
    }

    /// @brief Sets the @ref BSP::Hitbox pointer and whether this Hitbox is responsible for freeing
    /// it on destruction
    /// @param hitbox The @ref BSP::Hitbox pointer to set
    /// @param owns Whether this Hitbox is responsible for freeing the pointer on destruction
    /// @details Sets @ref m_bspHitbox to the provided `hitbox` and @ref m_ownsBSP to the provided
    /// boolean.
    void setBspHitbox(const BSP::Hitbox *hitbox, bool owns = false) {
        m_ownsBSP = owns;
        m_bspHitbox = hitbox;
    }

    /// @brief Sets the world position of the hitbox
    /// @param pos The world position to set
    void setWorldPos(const EGG::Vector3f &pos) {
        m_worldPos = pos;
    }

    /// @brief Sets the last world position of the hitbox
    /// @param pos The last world position to set
    void setLastPos(const EGG::Vector3f &pos) {
        m_lastPos = pos;
    }

    /// @endSetters

    void setLastPos(const EGG::Vector3f &scale, const EGG::Matrix34f &pose);

    /// @beginGetters

    /// @brief Retrieves the @ref BSP::Hitbox pointer associated with this Hitbox
    /// @return The @ref BSP::Hitbox pointer, @ref m_bspHitbox
    [[nodiscard]] const BSP::Hitbox *bspHitbox() const {
        return m_bspHitbox;
    }

    /// @brief Retrieves the world position of the hitbox
    /// @return The world position, @ref m_worldPos
    [[nodiscard]] const EGG::Vector3f &worldPos() const {
        return m_worldPos;
    }

    /// @brief Retrieves the last world position of the hitbox
    /// @return The last world position, @ref m_lastPos
    [[nodiscard]] const EGG::Vector3f &lastPos() const {
        return m_lastPos;
    }

    /// @brief Retrieves the position of the hitbox relative to the kart's position
    /// @return The relative position, @ref m_relPos
    [[nodiscard]] const EGG::Vector3f &relPos() const {
        return m_relPos;
    }

    /// @brief Retrieves the radius of the hitbox's sphere
    /// @return The radius, @ref m_radius
    [[nodiscard]] f32 radius() const {
        return m_radius;
    }

    /// @endGetters

private:
    const BSP::Hitbox *m_bspHitbox; ///< Pointer to the @ref BSP::Hitbox that this Hitbox represents
    f32 m_radius;                   ///< The radius of the hitbox's sphere
    EGG::Vector3f m_worldPos;       ///< The world position of the hitbox's sphere
    EGG::Vector3f m_lastPos;        ///< The world position in the previous frame
    EGG::Vector3f m_relPos;         ///< The position of the hitbox relative to the kart's position
    bool m_ownsBSP; ///< Whether this Hitbox's destructor should free the @ref BSP::Hitbox pointer
};

/// @brief Houses hitbox and collision info for a portion of the kart (body or wheel)
/// @details The game uses one group to represent the hitboxes of the kart's body, and each tire on
/// the kart has its own group containing a single hitbox. Various @ref Kart classes will modify the
/// collision data member in this class to reflect collisions that occur based off the hitboxes in
/// this group.
class CollisionGroup {
public:
    CollisionGroup();
    ~CollisionGroup();

    [[nodiscard]] f32 initHitboxes(const std::array<BSP::Hitbox, 16> &hitboxes);
    void createSingleHitbox(f32 radius, const EGG::Vector3f &relPos);

    void reset();
    void resetCollision();

    void setHitboxScale(f32 scale);

    /// @beginGetters

    /// @brief Retrieves the bounding radius of the collision group
    /// @return The bounding radius, @ref m_boundingRadius
    [[nodiscard]] f32 boundingRadius() const {
        return m_boundingRadius;
    }

    /// @brief Retrieves a specific hitbox by its index
    /// @param hitboxIdx The index of the hitbox to retrieve
    /// @return A ref to the hitbox at the specified index from @ref m_hitboxes
    [[nodiscard]] Hitbox &hitbox(u16 hitboxIdx) {
        return m_hitboxes[hitboxIdx];
    }

    /// @brief Retrieves a specific hitbox by its index
    /// @param hitboxIdx The index of the hitbox to retrieve
    /// @return A const ref to the hitbox at the specified index from @ref m_hitboxes
    [[nodiscard]] const Hitbox &hitbox(u16 hitboxIdx) const {
        return m_hitboxes[hitboxIdx];
    }

    /// @brief Retrieves the number of hitboxes in the collision group
    /// @return The number of hitboxes based on the size of @ref m_hitboxes
    [[nodiscard]] u16 hitboxCount() const {
        return m_hitboxes.size();
    }

    /// @brief Retrieves the collision data for the collision group
    /// @return Ref to the collision data, @ref m_collisionData
    [[nodiscard]] CollisionData &collisionData() {
        return m_collisionData;
    }

    /// @brief Retrieves the collision data for the collision group
    /// @return Const ref to the collision data, @ref m_collisionData
    [[nodiscard]] const CollisionData &collisionData() const {
        return m_collisionData;
    }

    /// @brief Gets the scale factor applied to all hitboxes in this group
    /// @return The scale factor applied to all hitboxes in this group, @ref m_hitboxScale
    [[nodiscard]] f32 hitboxScale() const {
        return m_hitboxScale;
    }

    /// @endGetters

private:
    [[nodiscard]] f32 computeCollisionLimits();

    f32 m_boundingRadius; ///< Radius of the sphere that encompasses all hitboxes in this group
    CollisionData m_collisionData;  ///< Stores the collision data for the group of hitboxes
    owning_span<Hitbox> m_hitboxes; ///< Stores the hitboxes for the collision group
    f32 m_hitboxScale;              ///< Scale factor applied to all hitboxes in this group
};

} // namespace Kinoko::Kart
