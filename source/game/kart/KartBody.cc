#include "KartBody.hh"

#include "game/kart/CollisionGroup.hh"
#include "game/kart/KartPhysics.hh"

#include <egg/math/Math.hh>

namespace Kinoko::Kart {

/// @addr{0x8056C394}
/// @brief Constructor
/// @param physics Pointer to the kart's physics subsystem
/// @details Saves a pointer to the kart's physics subsystem to @ref m_physics. Initializes
/// @ref m_leanAngle, @ref m_sinkDepth, and @ref m_targetSinkDepth to zero.
KartBody::KartBody(KartPhysics *physics) : m_physics(physics) {
    m_leanAngle = 0.0f;
    m_sinkDepth = 0.0f;
    m_targetSinkDepth = 0.0f;
}

/// @addr{0x8056CD84}
/// @brief Default virtual destructor
/// @note The derived classes are responsible for properly deleting the @ref KartPhysics object
KartBody::~KartBody() = default;

/// @addr{0x8056C604}
/// @brief Computes a matrix to represent wheel rotation. For karts, this is wheel-agnostic.
/// @param wheelIdx Unused, since kart wheels share the body's matrix
/// @param bodyMat The kart's full rotation and position as a matrix
/// @return The transformation matrix representing the wheel's rotation
/// @details For karts, this is simply the kart's full rotation and position.
/// @note OPT: the caller computes `bodyMat` once for all wheels, rather than once per wheel.
EGG::Matrix34f KartBody::wheelMatrix(u16 /*wheelIdx*/, const EGG::Matrix34f &bodyMat) {
    return bodyMat;
}

/// @addr{0x8056C458}
/// @brief Initializes the body's display-related parameters
/// @param kartDisp Parsed display parameters for karts
/// @param bikeDisp Parsed display parameters for bikes
/// @details Calls @ref setParams() with the provided parameters.
void KartBody::init(const KartParam::KartDisp &kartDisp, const KartParam::BikeDisp &bikeDisp) {
    setParams(kartDisp, bikeDisp);
}

/// @addr{0x8056C4B4}
/// @brief Resets the kart's body to default values
/// @details Calls @ref KartPhysics::reset() on @ref m_physics. Resets @ref m_leanAngle, @ref
/// m_sinkDepth, and @ref m_targetSinkDepth to zero.
void KartBody::reset() {
    m_physics->reset();
    m_leanAngle = 0.0f;
    m_sinkDepth = 0.0f;
    m_targetSinkDepth = 0.0f;
}

/// @addr{0x8056C9C4}
/// @brief Interpolates the current sink depth towards the target sink depth
/// @details Smoothly updates @ref m_sinkDepth to approach @ref m_targetSinkDepth using a fixed
/// `0.1f` interpolation rate.
void KartBody::calcSinkDepth() {
    constexpr f32 SINK_INTERP_RATE = 0.1f;

    m_sinkDepth += (m_targetSinkDepth - m_sinkDepth) * SINK_INTERP_RATE;
}

/// @addr{0x8056C950}
/// @brief Sets the target sink depth to the provided value if it's greater than the current
/// target sink depth
/// @param val The new target sink depth to try to set
void KartBody::trySetTargetSinkDepth(f32 val) {
    m_targetSinkDepth = std::max(val, m_targetSinkDepth);
}

/// @addr{0x8056C964}
/// @brief Updates the target sink depth based off of the current collision's intensity
/// @details Sets @ref m_targetSinkDepth to three times the intensity of the current collision.
void KartBody::calcTargetSinkDepth() {
    m_targetSinkDepth = 3.0f * static_cast<f32>(collisionData().intensity);
}

/// @addr{0x8056CCC0}
/// @brief Constructor
/// @param physics Pointer to the kart's physics subsystem
KartBodyKart::KartBodyKart(KartPhysics *physics) : KartBody(physics) {}

/// @addr{0x8056E494}
/// @brief Virtual destructor that destroys the underlying @ref KartPhysics subsystem
KartBodyKart::~KartBodyKart() {
    EGG::egg_delete(m_physics);
}

/// @addr{0x8056CDC4}
/// @copydoc KartBody::setParams()
/// @details No-op since we do not need to set any display-related parameters for karts.
void KartBodyKart::setParams(const KartParam::KartDisp &, const KartParam::BikeDisp &) {}

/// @addr{0x8056D858}
/// @brief Constructor
/// @param physics Pointer to the kart's physics subsystem
KartBodyBike::KartBodyBike(KartPhysics *physics) : KartBody(physics) {}

/// @addr{0x8056E2BC}
/// @brief Virtual destructor that destroys the underlying @ref KartPhysics subsystem
KartBodyBike::~KartBodyBike() {
    EGG::egg_delete(m_physics);
}

/// @addr{0x8056DD54}
/// @brief Computes a matrix to represent the rotation of a wheel
/// @param wheelIdx 0 for front wheel, 1 for rear wheel
/// @param bodyMat The bike's full rotation and position as a matrix
/// @return The transformation matrix representing the wheel's rotation
/// @details For the front wheel, we factor in the handlebar rotation.
/// For the rear wheel, we only factor in the kart's rotation.
/// @note OPT: the caller computes `bodyMat` once for all wheels, rather than once per wheel.
EGG::Matrix34f KartBodyBike::wheelMatrix(u16 wheelIdx, const EGG::Matrix34f &bodyMat) {
    if (wheelIdx != 0) {
        return bodyMat;
    }

    m_handleRotMat.setBase(3, m_handlePos * scale());
    EGG::Matrix34f tmp = bodyMat.multiplyTo(m_handleRotMat);

    EGG::Vector3f yRotation = EGG::Vector3f(0.0f, DEG2RAD * m_leanAngle, 0.0f);
    EGG::Matrix34f yRotMatrix = EGG::Matrix34f::fromR(yRotation);
    return tmp.multiplyTo(yRotMatrix);
}

/// @addr{0x8056D970}
/// @copydoc KartBody::setParams()
/// @details Caches the handlebar position and computes the handlebar rotation matrix for later use
/// in @ref wheelMatrix().
void KartBodyBike::setParams(const KartParam::KartDisp & /*kartDisp*/,
        const KartParam::BikeDisp &bikeDisp) {
    m_handlePos = bikeDisp.m_handlePos;
    m_handleRotMat.makeR(DEG2RAD * bikeDisp.m_handleRot);
}

/// @addr{0x8056E218}
/// @brief Constructor
/// @param physics Pointer to the kart's physics subsystem
KartBodyQuacker::KartBodyQuacker(KartPhysics *physics) : KartBodyBike(physics) {}

/// @addr{0x8056E42C}
/// @brief Default virtual destructor
KartBodyQuacker::~KartBodyQuacker() = default;

/// @addr{0x8056E2FC}
/// @brief Computes a matrix to represent wheel rotation. For Quacker, this is wheel-agnostic.
/// @param wheelIdx Unused, since the Quacker's wheels share the body's matrix
/// @param bodyMat The bike's full rotation and position as a matrix
/// @return The transformation matrix representing the wheel's rotation
EGG::Matrix34f KartBodyQuacker::wheelMatrix(u16 /*wheelIdx*/, const EGG::Matrix34f &bodyMat) {
    return bodyMat;
}

} // namespace Kinoko::Kart
