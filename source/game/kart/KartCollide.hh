#pragma once

#include "game/kart/KartObjectProxy.hh"
#include "game/kart/KartPullPath.hh"
#include "game/kart/Reaction.hh"

#include <egg/math/BoundBox.hh>
#include <egg/math/Matrix.hh>

namespace Kinoko {

namespace Field {

struct CollisionInfo;

} // namespace Field

namespace Kart {

enum class Action;
class CollisionGroup;
class Hitbox;

/// @brief Manages body+wheel collision and its influence on position/velocity/etc
class KartCollide : private KartObjectProxy {
public:
    /// @brief Represents the different surface types that a kart is currently colliding with
    enum class eSurfaceFlags {
        Wall = 0,          ///< The kart is currently colliding with wall KCL
        SolidOOB = 1,      ///< The kart is currently colliding with out-of-bounds KCL
        ObjectWall = 2,    ///< The kart is currently colliding with an object that acts as a wall
        ObjectWall3 = 3,   ///< The kart is currently colliding with an object that acts as Wall3
        BoostRamp = 4,     ///< The kart is currently colliding with boost ramp KCL
        Offroad = 6,       ///< The kart is currently colliding with offroad KCL @unused
        Trickable = 11,    ///< The kart is currently colliding with trickable KCL
        NotTrickable = 12, ///< The kart is currently colliding with non-trickable KCL
        EndHalfPipe = 16,  ///< The kart is colliding with the end of half-pipe KCL
    };

    /// @brief A bitfield of @ref eSurfaceFlags that represents the surface types that a kart is
    /// currently colliding with
    typedef EGG::TBitFlag<u32, eSurfaceFlags> SurfaceFlags;

    KartCollide();
    ~KartCollide() override;

    void init();
    void setHitboxLastPos();
    void findCollision();
    void calcRebound();
    void calcFloorEffect();
    void calcBeforeRespawnAndShrink();
    void activateOob(bool detachCamera, Field::KCLTypeMask *mask, bool somethingCPU,
            bool somethingBullet);
    void calcWheelCollision(u16 wheelIdx, CollisionGroup *hitboxGroup, const EGG::Vector3f &colVel,
            const EGG::Vector3f &center, f32 radius);
    void calcBoundingRadius();
    void calcObjectCollision();
    void applySomeFloorMoment(f32 down, f32 rate, CollisionGroup *hitboxGroup,
            const EGG::Vector3f &forward, const EGG::Vector3f &nextDir, const EGG::Vector3f &speed,
            bool b1, bool b2, bool b3);
    void calcFloorMomentScalar();
    void applyWeakFloorMomentScalar();

    /// @beginSetters

    /// @brief Sets the tangent offset vector for the kart
    /// @param v The tangent offset vector
    void setTangentOff(const EGG::Vector3f &v) {
        m_tangentOff = v;
    }

    /// @brief Sets the movement vector for the kart
    /// @param v The movement vector
    void setMovement(const EGG::Vector3f &v) {
        m_movement = v;
    }

    /// @brief Sets the world-space inverse inertia tensor of the kart
    /// @param worldInvInertiaTensor The world-space inverse inertia tensor to set for the kart
    void setWorldInvInertiaTensor(const EGG::Matrix34f &worldInvInertiaTensor) {
        m_worldInvInertiaTensor = worldInvInertiaTensor;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Gets the @ref KartPullPath instance associated with this kart
    /// @return Ref to the @ref KartPullPath instance associated with this kart, @ref m_pullPath
    [[nodiscard]] KartPullPath &pullPath() {
        return m_pullPath;
    }

    /// @brief Gets the @ref KartPullPath instance associated with this kart
    /// @return Const ref to the @ref KartPullPath instance associated with this kart, @ref
    /// m_pullPath
    [[nodiscard]] const KartPullPath &pullPath() const {
        return m_pullPath;
    }

    /// @brief Gets the bounding radius of the kart
    /// @return The bounding radius of the kart, @ref m_boundingRadius
    [[nodiscard]] f32 boundingRadius() const {
        return m_boundingRadius;
    }

    /// @brief Gets the floor moment rate of the kart
    /// @return The floor moment rate of the kart, @ref m_floorMomentScalar
    [[nodiscard]] f32 floorMomentRate() const {
        return m_floorMomentScalar;
    }

    /// @brief Gets the surface flags of the kart
    /// @return Const ref to the surface flags of the kart, @ref m_surfaceFlags
    [[nodiscard]] const SurfaceFlags &surfaceFlags() const {
        return m_surfaceFlags;
    }

    /// @brief Gets the accumulated collision hit depths vector
    /// @return Const ref to the accumulated collision hit depths vector, @ref m_tangentOff
    [[nodiscard]] const EGG::Vector3f &tangentOff() const {
        return m_tangentOff;
    }

    /// @brief Gets the movement vector of the kart
    /// @return Const ref to the movement vector of the kart, @ref m_movement
    [[nodiscard]] const EGG::Vector3f &movement() const {
        return m_movement;
    }

    /// @brief Gets the sum of the hitbox bottom heights for soft wall collisions
    /// @return The sum of the hitbox bottom heights for soft wall collisions, @ref
    /// m_sumSoftwallBottomHeight
    [[nodiscard]] f32 sumHitboxBottomHeightSoftWall() const {
        return m_sumSoftwallBottomHeight;
    }

    /// @brief Gets the number of soft wall collisions the kart has experienced
    /// @return The number of soft wall collisions the kart has experienced, @ref
    /// m_numSoftWallCollisions
    [[nodiscard]] u16 numSoftWallCollisions() const {
        return m_numSoftWallCollisions;
    }

    /// @brief Gets the sum of the hitbox bottom heights for floor-only collisions
    /// @return The sum of the hitbox bottom heights for floor-only collisions, @ref
    /// m_sumFloorBottomHeight
    [[nodiscard]] f32 sumHitboxBottomHeightFloorOnly() const {
        return m_sumFloorBottomHeight;
    }

    /// @brief Gets the number of floor-only collisions the kart has experienced
    /// @return The number of floor-only collisions the kart has experienced, @ref
    /// m_numFloorOnlyCollisions
    [[nodiscard]] u16 numFloorOnlyCollisions() const {
        return m_numFloorOnlyCollisions;
    }

    /// @brief Gets the perpendicularity of the collision
    /// @return The perpendicularity of the collision, @ref m_colPerpendicularity
    [[nodiscard]] f32 colPerpendicularity() const {
        return m_colPerpendicularity;
    }

    /// @brief Gets the number of frames until the kart is respawned after triggering OOB
    /// @return The number of frames until the kart is respawned after triggering OOB, @ref
    /// m_respawnTimer
    [[nodiscard]] s16 respawnTimer() const {
        return m_respawnTimer;
    }

    /// @brief Gets the number of frames the kart has been colliding with solid OOB collision
    /// @return The number of frames the kart has been colliding with solid OOB collision, @ref
    /// m_solidOobTimer
    [[nodiscard]] s16 solidOobTimer() const {
        return m_solidOobTimer;
    }

    /// @brief Gets the cooldown timer that prevents repeated shrink ejections
    /// @return The cooldown timer that prevents repeated shrink ejections, @ref m_shrinkTimer
    [[nodiscard]] s16 shrinkTimer() const {
        return m_shrinkTimer;
    }

    /// @brief Gets the cooldown frames after hitting @ref Field::ObjectId::DummyPole
    /// @return The cooldown frames after hitting @ref Field::ObjectId::DummyPole, @ref
    /// m_poleAngVelTimer
    [[nodiscard]] s16 poleAngVelTimer() const {
        return m_poleAngVelTimer;
    }

    /// @brief Gets the yaw induced by hitting @ref Field::ObjectId::DummyPole
    /// @return The yaw induced by hitting @ref Field::ObjectId::DummyPole, @ref m_poleYaw
    [[nodiscard]] f32 poleYaw() const {
        return m_poleYaw;
    }

    /// @brief Gets the accumulated hit direction of all colliding walls
    /// @return The accumulated hit direction of all colliding walls, @ref m_totalReactionWallNrm
    [[nodiscard]] const EGG::Vector3f &totalReactionWallNrm() const {
        return m_totalReactionWallNrm;
    }

    /// @brief Gets the smoothed back direction of the kart
    /// @return The smoothed back direction of the kart, @ref m_smoothedBack
    [[nodiscard]] f32 smoothedBack() const {
        return m_smoothedBack;
    }

    /// @endGetters

    static void SetFloorColInfo(CollisionData &colData, const EGG::Vector3f &relPos,
            const EGG::Vector3f &vel, const EGG::Vector3f &floorNrm);

private:
    /// @brief Function pointer type for a function that represents an object collision handler
    /// @param idx The index of the colliding object's hit depth in @ref
    /// Field::ObjectDirector::m_hitDepths
    typedef Action (KartCollide::*ObjectCollisionHandler)(size_t idx);

    /* ================================ *
     *     OBJECT COLLISION HANDLERS
     * ================================ */

    Action handleReactNone(size_t idx);
    Action handleReactWall(size_t idx);
    Action handleReactSpinOnce(size_t idx);
    Action handleReactSpinTwice(size_t idx);
    Action handleReactFireSpin(size_t idx);
    Action handleReactSmallLaunch(size_t idx);
    Action handleReactLaunchAwayFlipOnce(size_t idx);
    Action handleReactLaunchSpinLoseItem(size_t idx);
    Action handleReactLaunchAwayFlipTwice(size_t idx);
    Action handleReactLongCrushLoseItem(size_t idx);
    Action handleReactSmallBump(size_t idx);
    Action handleReactSpinShrink(size_t idx);
    Action handleReactHighLaunchLoseItem(size_t idx);
    Action handleReactWeakWall(size_t idx);
    Action handleReactOffroad(size_t idx);
    Action handleReactSideways(size_t idx);
    Action handleReactWall3(size_t idx);
    Action handleReactRubberWall(size_t idx);
    Action handleReactUntrickableJumpPad(size_t idx);
    Action handleReactShortCrushLoseItem(size_t idx);
    Action handleReactCrushRespawn(size_t idx);
    Action handleReactExplosionLoseItem(size_t idx);

    void applyRebound(f32 reboundScalar, f32 reboundVelAmt, bool lockXZ, bool addExtVelY);
    void calcBodyCollision(f32 totalScale, f32 sinkDepth, const EGG::Quatf &rot,
            const EGG::Vector3f &scale);
    [[nodiscard]] bool accumulateBodyCollision(CollisionData &colData, const Hitbox &hitbox,
            EGG::BoundBox3f &minMax, EGG::Vector3f &relPos, s32 &count,
            const Field::KCLTypeMask &mask, const Field::CollisionInfo &colInfo) const;
    void applyBodyCollision(CollisionData &colData, const EGG::Vector3f &movement,
            const EGG::Vector3f &posRel, s32 count);
    void calcLeanCollision(Field::KCLTypeMask *maskOut, const EGG::Vector3f &pos, bool checkDir);
    void calcSideCollision(CollisionData &colData, Hitbox &hitbox, Field::CollisionInfo *colInfo);
    void calcTriggers(Field::KCLTypeMask *mask);
    void calcFallBoundary(Field::KCLTypeMask *mask, bool shortBoundary);
    void calcPoleTimer();
    void processBody(CollisionData &colData, Hitbox &hitbox, Field::CollisionInfo *colInfo,
            const Field::KCLTypeMask &mask);
    void processMovingWater(CollisionData &colData, const Field::KCLTypeMask &mask);
    void processFloor(CollisionData &colData, Hitbox &hitbox, const Field::KCLTypeMask &mask,
            bool wheel);
    void processCannon();
    void processWheel(CollisionData &colData, Hitbox &hitbox, const Field::KCLTypeMask &mask);

    [[nodiscard]] static bool ProcessWall(CollisionData &colData, const Field::KCLTypeMask &mask);

    KartPullPath m_pullPath; ///< The state of the pull path that the kart is currently following
    f32 m_boundingRadius; ///< The radius of the sphere that encompasses the kart's body and wheels
    f32 m_floorMomentScalar; ///< Controls how fast the kart's floor alignment is corrected
    EGG::Vector3f m_totalReactionWallNrm; ///< Accumulated hit direction of all colliding walls
    SurfaceFlags m_surfaceFlags;   ///< The surface types that the kart is currently colliding with
    EGG::Vector3f m_tangentOff;    ///< Accumulated hit depths of all colliding objects
    EGG::Vector3f m_movement;      ///< Represents the actual movement of the kart after collision
    s16 m_respawnTimer;            ///< After triggering OOB, frames until the kart is respawned
    s16 m_solidOobTimer;           ///< Frames the kart has been colliding with solid OOB collision
    s16 m_shrinkTimer;             ///< Cooldown timer to prevent repeated shrink ejections
    f32 m_smoothedBack;            ///< Smoothed back direction of the kart
    f32 m_sumSoftwallBottomHeight; ///< Accumulated bottom height of all colliding soft walls
    u16 m_numSoftWallCollisions;   ///< Number of soft wall collisions that have occurred this frame
    f32 m_sumFloorBottomHeight;    ///< Accumulated bottom height of all colliding floor KCL
    u16 m_numFloorOnlyCollisions;  ///< Number of floor collisions without soft wall collisions
    s16 m_poleAngVelTimer;     ///< Cooldown frames after hitting @ref Field::ObjectId::DummyPole
    f32 m_poleYaw;             ///< Yaw induced by hitting @ref Field::ObjectId::DummyPole
    f32 m_colPerpendicularity; ///< Dot product between floor and colliding wall normals

    /// @brief The world-space inverse inertia tensor of the kart
    /// @details We cache this value in Kinoko to avoid unnecessary recomputation in @ref
    /// applySomeFloorMoment().
    EGG::Matrix34f m_worldInvInertiaTensor;

    /// @brief The maximum number of reactions, used for array sizing
    static constexpr size_t MAX_REACTION = static_cast<size_t>(Reaction::Max);

    /// @brief Array of function pointers to the object collision handlers, indexed by @ref Reaction
    static constexpr std::array<ObjectCollisionHandler, MAX_REACTION> OBJECT_COLLISION_HANDLERS = {{
            &KartCollide::handleReactNone,                ///< @ref Reaction::None
            &KartCollide::handleReactNone,                ///< Unused
            &KartCollide::handleReactNone,                ///< Unused
            &KartCollide::handleReactNone,                ///< @ref Reaction::UNK_3
            &KartCollide::handleReactNone,                ///< @ref Reaction::UNK_4
            &KartCollide::handleReactNone,                ///< @ref Reaction::UNK_5
            &KartCollide::handleReactNone,                ///< Unused
            &KartCollide::handleReactNone,                ///< @ref Reaction::UNK_7
            &KartCollide::handleReactWall,                ///< @ref Reaction::Wall
            &KartCollide::handleReactSpinOnce,            ///< @ref Reaction::SpinOnce
            &KartCollide::handleReactSpinTwice,           ///< @ref Reaction::SpinTwice
            &KartCollide::handleReactFireSpin,            ///< @ref Reaction::FireSpin
            &KartCollide::handleReactNone,                ///< @ref Reaction::ClipThroughSomeSpeed
            &KartCollide::handleReactSmallLaunch,         ///< @ref Reaction::SmallLaunch
            &KartCollide::handleReactLaunchAwayFlipOnce,  ///< @ref Reaction::LaunchAwayFlipOnce
            &KartCollide::handleReactLaunchSpinLoseItem,  ///< @ref Reaction::LaunchSpinLoseItem
            &KartCollide::handleReactLaunchAwayFlipTwice, ///< @ref Reaction::LaunchAwayFlipTwice
            &KartCollide::handleReactLongCrushLoseItem,   ///< @ref Reaction::LongCrushLoseItem
            &KartCollide::handleReactSmallBump,           ///< @ref Reaction::SmallBump
            &KartCollide::handleReactNone,                ///< @ref Reaction::BigBump
            &KartCollide::handleReactSpinShrink,          ///< @ref Reaction::SpinShrink
            &KartCollide::handleReactHighLaunchLoseItem,  ///< @ref Reaction::HighLaunchLoseItem
            &KartCollide::handleReactNone,                ///< @ref Reaction::SpinHitSomeSpeed
            &KartCollide::handleReactWeakWall,            ///< @ref Reaction::WeakWall
            &KartCollide::handleReactOffroad,             ///< @ref Reaction::Offroad
            &KartCollide::handleReactSideways,            ///< @ref Reaction::Sideways
            &KartCollide::handleReactWall3,               ///< @ref Reaction::Wall3
            &KartCollide::handleReactRubberWall,          ///< @ref Reaction::RubberWall
            &KartCollide::handleReactNone,                ///< @ref Reaction::Wall2
            &KartCollide::handleReactUntrickableJumpPad,  ///< @ref Reaction::UntrickableJumpPad
            &KartCollide::handleReactShortCrushLoseItem,  ///< @ref Reaction::ShortCrushLoseItem
            &KartCollide::handleReactCrushRespawn,        ///< @ref Reaction::CrushRespawn
            &KartCollide::handleReactExplosionLoseItem,   ///< @ref Reaction::ExplosionLoseItem
    }};
};

} // namespace Kart

} // namespace Kinoko
