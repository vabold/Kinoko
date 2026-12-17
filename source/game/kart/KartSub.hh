#pragma once

#include "game/kart/KartObjectProxy.hh"

namespace Kinoko::Kart {

class KartObject;

/// @brief Manages the lifecycle of a few @ref Kart subsystems and is responsible for the high-level
/// two-pass physics calculations
class KartSub : private KartObjectProxy {
public:
    KartSub();
    ~KartSub() override;

    void createSubsystems(bool isBike, const KartParam::Stats &stats);
    void copyPointers(KartAccessor &pointers);
    void init();
    void initAABB(KartAccessor &accessor, KartObject *object);
    void initPhysicsValues();

    void calcPass0();
    void calcPass1();
    void updateSuspOvertravel(const EGG::Vector3f &suspOvertravel);

    /// @beginGetters

    /// @brief Gets the suspension scale for the kart
    /// @return The current suspension scale value, @ref m_suspScale
    [[nodiscard]] f32 suspScale() const {
        return m_suspScale;
    }

    /// @brief Gets the max suspension overtravel across all wheels
    /// @return The max suspension overtravel across all wheels, @ref m_maxSuspOvertravel
    [[nodiscard]] const EGG::Vector3f &maxSuspOvertravel() const {
        return m_maxSuspOvertravel;
    }

    /// @brief Gets the min suspension overtravel across all wheels
    /// @return The min suspension overtravel across all wheels, @ref m_minSuspOvertravel
    [[nodiscard]] const EGG::Vector3f &minSuspOvertravel() const {
        return m_minSuspOvertravel;
    }

    /// @brief Gets the number of floors collided this frame by the body or wheels
    /// @return The number of floors collided this frame by the body or wheels, @ref
    /// m_floorCollisionCount
    [[nodiscard]] u16 floorCollisionCount() const {
        return m_floorCollisionCount;
    }

    /// @brief Gets the number of moving objects collided this frame
    /// @return The number of moving objects collided this frame, @ref m_movingObjCollisionCount
    [[nodiscard]] u16 movingObjCollisionCount() const {
        return m_movingObjCollisionCount;
    }

    /// @brief Gets the number of moving water collisions this frame
    /// @return The number of moving water collisions this frame, @ref m_movingWaterCollisionCount
    [[nodiscard]] u16 movingWaterCollisionCount() const {
        return m_movingWaterCollisionCount;
    }

    /// @brief Gets the accumulated road velocity from moving object floor collisions
    /// @return The accumulated road velocity from moving object floor collisions, @ref m_objVel
    [[nodiscard]] const EGG::Vector3f &objVel() const {
        return m_objVel;
    }

    /// @brief Gets the number of frames to apply movement from wall collision
    /// @return The number of frames to apply movement from wall collision, @ref
    /// m_sideCollisionTimer
    [[nodiscard]] s16 sideCollisionTimer() const {
        return m_sideCollisionTimer;
    }

    /// @brief Gets the dot product between floor and colliding wall normals
    /// @return The dot product between floor and colliding wall normals, @ref m_colPerpendicularity
    [[nodiscard]] f32 colPerpendicularity() const {
        return m_colPerpendicularity;
    }

    /// @endGetters

private:
    void resetPhysics();
    void resizeAABB(f32 radiusScale);
    void addFloor(const CollisionData &, bool);
    void calcSoftWall();
    void calcMovingObj();
    void calcMovingWater();

    KartMove *m_move;                  ///< Pointer to the @ref KartMove subsystem
    KartAction *m_action;              ///< Pointer to the @ref KartAction subsystem
    KartCollide *m_collide;            ///< Pointer to the @ref KartCollide subsystem
    KartState *m_state;                ///< Pointer to the @ref KartState subsystem
    EGG::Vector3f m_maxSuspOvertravel; ///< Max suspension overtravel across all wheels
    EGG::Vector3f m_minSuspOvertravel; ///< Min suspension overtravel across all wheels
    u16 m_floorCollisionCount;         ///< Num of floors collided this frame by the body or wheels
    u16 m_movingObjCollisionCount;     ///< Number of moving objects collided this frame
    u16 m_movingWaterCollisionCount;   ///< Number of moving water collisions this frame
    EGG::Vector3f m_objVel;    ///< Accumulated road velocity from moving object floor collisions
    s16 m_sideCollisionTimer;  ///< Number of frames to apply movement from wall collision
    f32 m_colPerpendicularity; ///< Dot product between floor and colliding wall normals
    f32 m_suspScale; ///< Vertical scale clamped to the vehicle's shrink scale; scales suspension

    static constexpr f32 GRAVITY = -1.3f; ///< Default gravitational force
};

} // namespace Kinoko::Kart
