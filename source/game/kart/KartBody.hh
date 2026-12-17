#pragma once

#include "game/kart/KartObjectProxy.hh"

#include <egg/math/Matrix.hh>

namespace Kinoko::Kart {

class KartPhysics;

/// @brief Represents the body of a general vehicle
/// @details This class owns the @ref KartPhysics object for this kart. It also tracks the current
/// and target sink depth of the kart, which represents how far the kart can sink into the ground in
/// response to the colliding @ref CollisionData::intensity.
class KartBody : protected KartObjectProxy {
public:
    KartBody(KartPhysics *physics);
    virtual ~KartBody();

    [[nodiscard]] virtual EGG::Matrix34f wheelMatrix(u16 wheelIdx, const EGG::Matrix34f &bodyMat);

    void init(const KartParam::KartDisp &kartDisp, const KartParam::BikeDisp &bikeDisp);
    void reset();
    void calcSinkDepth();
    void trySetTargetSinkDepth(f32 val);
    void calcTargetSinkDepth();

    /// @beginSetters

    /// @addr{0x8056E424}
    /// @brief Sets the lean angle of the kart
    /// @param val The new lean angle to set
    void setLeanAngle(f32 val) {
        m_leanAngle = val;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Gets a pointer to the underlying @ref KartPhysics instance
    /// @return A pointer to the underlying @ref KartPhysics instance, @ref m_physics
    [[nodiscard]] KartPhysics *physics() const {
        return m_physics;
    }

    /// @brief Gets the current sink depth of the kart
    /// @return The current sink depth, @ref m_sinkDepth
    [[nodiscard]] f32 sinkDepth() const {
        return m_sinkDepth;
    }

    /// @brief Gets the lean angle of the kart incurred from drifting, SSMT, or burnout
    /// @return The lean angle of the kart incurred from drifting, SSMT, or burnout, @ref
    /// m_leanAngle
    [[nodiscard]] f32 leanAngle() const {
        return m_leanAngle;
    }

    /// @brief Gets the maximum vehicle offset applied downward into collision
    /// @return The maximum vehicle offset applied downward into collision, @ref m_targetSinkDepth
    [[nodiscard]] f32 targetSinkDepth() const {
        return m_targetSinkDepth;
    }

    /// @endGetters

protected:
    KartPhysics *const m_physics; ///< Pointer to the kart's physics subsystem
    f32 m_leanAngle;       ///< Lean angle of the kart incurred from drifting, SSMT, or burnout
    f32 m_sinkDepth;       ///< Current smoothed vehicle offset applied downward into collision
    f32 m_targetSinkDepth; ///< Maximum vehicle offset applied downward into collision

private:
    /// @brief Sets display-related parameters for the vehicle
    /// @param kartDisp Parsed display parameters for karts
    /// @param bikeDisp Parsed display parameters for bikes
    virtual void setParams(const KartParam::KartDisp &kartDisp,
            const KartParam::BikeDisp &bikeDisp) = 0;
};

/// @brief Represents the body of a kart
class KartBodyKart final : public KartBody {
public:
    KartBodyKart(KartPhysics *physics);
    ~KartBodyKart() override;

private:
    void setParams(const KartParam::KartDisp &kartDisp,
            const KartParam::BikeDisp &bikeDisp) override;
};

/// @brief Represents the body of a bike
/// @details Overrides the wheelMatrix() function to factor in handlebar rotation for the front
/// wheel.
class KartBodyBike : public KartBody {
public:
    KartBodyBike(KartPhysics *physics);
    ~KartBodyBike() override;

    [[nodiscard]] EGG::Matrix34f wheelMatrix(u16 wheelIdx, const EGG::Matrix34f &bodyMat) override;

private:
    void setParams(const KartParam::KartDisp &kartDisp,
            const KartParam::BikeDisp &bikeDisp) override;

    EGG::Vector3f m_handlePos; ///< Relative position of the handlebars

    /// @brief The rotation of the handlebar
    /// @details OPT: Prevents unnecessarily recalculating the handlebar rotation matrix every frame
    /// in wheelMatrix().
    EGG::Matrix34f m_handleRotMat;
};

/// @brief Represents the body of the Quacker
/// @details For the purposes of Kinoko, this effectively behaves the same as @ref KartBody in
/// terms of @ref wheelMatrix(). We keep it separate to maintain clarity and accuracy of the `@addr`
/// Doxygen annotations.
class KartBodyQuacker : public KartBodyBike {
public:
    KartBodyQuacker(KartPhysics *physics);
    ~KartBodyQuacker() override;

    [[nodiscard]] EGG::Matrix34f wheelMatrix(u16 wheelIdx, const EGG::Matrix34f &bodyMat) override;
};

} // namespace Kinoko::Kart
