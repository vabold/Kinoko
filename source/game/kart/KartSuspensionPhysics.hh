#pragma once

#include "game/kart/KartObjectProxy.hh"

namespace Kinoko::Kart {

class CollisionGroup;

/// @brief Manages wheel physics and collision checks
/// @details Each wheel corresponds to a @ref CollisionGroup with a single hitbox for the tire.
class WheelPhysics : private KartObjectProxy {
public:
    WheelPhysics(u16 wheelIdx, u16 bspWheelIdx);
    ~WheelPhysics() override;

    void init();
    void initBsp();
    void reset();
    void realign(const EGG::Vector3f &bottom, const EGG::Vector3f &vehicleMovement);
    void calcCollision(const EGG::Vector3f &bottom, const EGG::Vector3f &topmostPos);
    void calcSuspension(const EGG::Vector3f &forward);

    /// @beginSetters

    /// @brief Sets the current suspension travel distance
    /// @param suspTravel The new suspension travel distance to set
    void setSuspTravel(f32 suspTravel) {
        m_suspTravel = suspTravel;
    }

    /// @brief Sets the current position of the wheel
    /// @param pos The new position to set
    void setPos(const EGG::Vector3f &pos) {
        m_pos = pos;
    }

    /// @brief Sets the last position of the wheel
    /// @param pos The new last position to set
    void setLastPos(const EGG::Vector3f &pos) {
        m_lastPos = pos;
    }

    /// @brief Sets the offset between the tire's position and the topmost point of the suspension
    /// @param pos The new distance to set
    void setLastTopDiff(const EGG::Vector3f &pos) {
        m_lastTopDiff = pos;
    }

    /// @brief Sets the position at the bottom outer edge of the wheel
    /// @param pos The new wheel edge position to set
    void setWheelEdgePos(const EGG::Vector3f &pos) {
        m_wheelEdgePos = pos;
    }

    /// @brief Sets the velocity of the wheel
    /// @param vec The new velocity to set
    void setColVel(const EGG::Vector3f &vec) {
        m_colVel = vec;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Gets the current position of the tire
    /// @return The current world position of the tire, @ref m_pos
    [[nodiscard]] const EGG::Vector3f &pos() const {
        return m_pos;
    }

    /// @brief Gets the distance between the tire and its topmost point of the suspension
    /// @return The distance between the tire and the topmost point of the suspension, @ref
    /// m_lastTopDiff
    [[nodiscard]] const EGG::Vector3f &lastTopDiff() const {
        return m_lastTopDiff;
    }

    /// @brief Gets the current suspension travel distance
    /// @return The current suspension travel distance, @ref m_suspTravel
    [[nodiscard]] f32 suspTravel() const {
        return m_suspTravel;
    }

    /// @brief Gets the topmost point of the suspension
    /// @return The topmost point of the suspension, @ref m_topmostPos
    [[nodiscard]] const EGG::Vector3f &topmostPos() const {
        return m_topmostPos;
    }

    /// @brief Gets the collision group associated with this wheel
    /// @return Pointer to the collision group, @ref m_hitboxGroup
    [[nodiscard]] CollisionGroup *hitboxGroup() {
        return m_hitboxGroup;
    }

    /// @brief Gets the collision group associated with this wheel
    /// @return Const pointer to the collision group, @ref m_hitboxGroup
    [[nodiscard]] const CollisionGroup *hitboxGroup() const {
        return m_hitboxGroup;
    }

    /// @brief Gets the wheel's velocity relative to the vehicle body
    /// @return The wheel's relative velocity, @ref m_relVel
    [[nodiscard]] const EGG::Vector3f &relVel() const {
        return m_relVel;
    }

    /// @brief Gets the position at the bottom outer edge of the wheel
    /// @return The position at the bottom outer edge of the wheel, @ref m_wheelEdgePos
    [[nodiscard]] const EGG::Vector3f &wheelEdgePos() const {
        return m_wheelEdgePos;
    }

    /// @brief Gets the current smoothed wheel radius
    /// @return The current smoothed wheel radius, @ref m_effectiveRadius
    [[nodiscard]] f32 effectiveRadius() const {
        return m_effectiveRadius;
    }

    /// @brief Checks if the suspension has overtravel
    /// @return The value of @ref m_isOvertravel
    [[nodiscard]] f32 isOvertravel() const {
        return m_isOvertravel;
    }

    /// @brief Gets the previous frame's world position of the tire
    /// @return The previous frame's world position of the tire, @ref m_lastPos
    [[nodiscard]] const EGG::Vector3f &lastPos() const {
        return m_lastPos;
    }

    /// @brief Gets the wheel's velocity for the purpose of collision checks
    /// @return The wheel's velocity for the purpose of collision checks, @ref m_colVel
    [[nodiscard]] const EGG::Vector3f &colVel() const {
        return m_colVel;
    }

    /// @brief Gets the target wheel radius
    /// @return The target wheel radius, @ref m_targetEffectiveRadius
    [[nodiscard]] f32 targetEffectiveRadius() const {
        return m_targetEffectiveRadius;
    }

    /// @endGetters

private:
    const u16 m_wheelIdx;          ///< Index of this tire in the kart's array of wheels
    const u16 m_bspWheelIdx;       ///< Index of this tire in the BSP's array of wheels
    const BSP::Wheel *m_bspWheel;  ///< Pointer to the corresponding wheel in the BSP data
    CollisionGroup *m_hitboxGroup; ///< Pointer to the @ref CollisionGroup for this wheel
    EGG::Vector3f m_pos;           ///< The current world position of the tire
    EGG::Vector3f m_lastPos;       ///< The previous frame's world position of the tire
    EGG::Vector3f m_lastTopDiff;   ///< Difference between @ref m_pos and the topmost position
    f32 m_suspTravel;              ///< Current suspension travel distance
    EGG::Vector3f m_colVel;        ///< The wheel's velocity for the purpose of collision checks
    EGG::Vector3f m_relVel;        ///< Wheel velocity relative to the vehicle body
    EGG::Vector3f m_wheelEdgePos;  ///< Position at the bottom outer edge of the wheel
    f32 m_effectiveRadius;         ///< Current smoothed wheel radius
    f32 m_targetEffectiveRadius;   ///< The target wheel radius
    f32 m_isOvertravel;            ///< `1.0f` if the suspension has overtravel, `0.0f` otherwise
    EGG::Vector3f m_topmostPos;    ///< World position of the top of the suspension
};

/// @brief Physics for a single wheel's suspension
/// @details Also owns the underlying @ref WheelPhysics subsystem.
class KartSuspensionPhysics : private KartObjectProxy {
public:
    /// @brief Describes the type of tire for the purpose of computing relative position
    /// @details Every other kart tire is a mirror of the first. Bikes do not leverage this.
    enum class TireType {
        Kart,          ///< Standard kart tire
        KartReflected, ///< Mirrored kart tire
        Bike,          ///< Standard bike tire
    };

    KartSuspensionPhysics(u16 wheelIdx, TireType tireType, u16 bspWheelIdx);
    ~KartSuspensionPhysics() override;

    void init();
    void reset();
    void setInitialState();
    void calcCollision(const EGG::Vector3f &gravity, const EGG::Matrix34f &mat);
    void calcSuspension(const EGG::Vector3f &forward, const EGG::Vector3f &vehicleMovement);

    /// @beginGetters

    /// @brief Gets the type of tire corresponding to this suspension
    /// @return The type of tire corresponding to this suspension, @ref m_tireType
    [[nodiscard]] TireType tireType() const {
        return m_tireType;
    }

    /// @brief Gets @ref BSP::Wheel::maxTravel scaled by @ref KartSub::m_suspScale
    /// @return @ref BSP::Wheel::maxTravel scaled by @ref KartSub::m_suspScale, @ref
    /// m_maxTravelScaled
    [[nodiscard]] f32 maxTravelScaled() const {
        return m_maxTravelScaled;
    }

    /// @brief Gets the "down" direction along the suspension axis
    /// @return The "down" direction along the suspension axis, @ref m_bottomDir
    [[nodiscard]] const EGG::Vector3f &bottomDir() const {
        return m_bottomDir;
    }

    /// @endGetters

private:
    const BSP::Wheel *m_bspWheel; ///< Pointer to the corresponding wheel in the BSP data
    WheelPhysics *m_tirePhysics;  ///< Pointer to the underlying @ref WheelPhysics subsystem
    const TireType m_tireType;    ///< The type of tire corresponding to this suspension
    const u16 m_bspWheelIdx;      ///< Index of this tire in the BSP's array of wheels
    const u16 m_wheelIdx;         ///< Index of this tire in the kart's array of wheels
    EGG::Vector3f m_topmostPos;   ///< World position of the top of the suspension
    f32 m_maxTravelScaled;     ///< @ref BSP::Wheel::maxTravel scaled by @ref KartSub::m_suspScale
    EGG::Vector3f m_bottomDir; ///< The "down" direction along the suspension axis

    /// @brief @ref m_bottomDir before applying the wheel matrix
    /// @details OPT: Prevents frequent recalculation of the local bottom direction, which doesn't
    /// change after the wheel is initialized.
    EGG::Vector3f m_localBottomDir;
};

} // namespace Kinoko::Kart
