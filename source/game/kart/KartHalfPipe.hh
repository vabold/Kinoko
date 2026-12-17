#pragma once

#include "game/kart/KartObjectProxy.hh"

#include <egg/math/Quat.hh>

namespace Kinoko {

namespace System {

enum class Trick;

} // namespace System

namespace Kart {

/// @brief Handles the physics and boosts associated with zippers
/// @details Responsible for managing collision checks against half-pipe zippers, deriving the
/// duration of airtime based off initial direction and speed, calculating the rotation of the kart
/// while performing a trick, and applying variable length boosts after landing from the zipper.
class KartHalfPipe : private KartObjectProxy {
public:
    /// @brief The type of trick being performed
    enum class StuntType {
        None = -1,     ///< No trick is being performed
        Backflip = 0,  ///< The kart is performing a backflip
        Frontflip = 1, ///< The kart is performing a frontflip
        Side360 = 2,   ///< The kart is performing a 360-degree side trick
        Backside = 3,  ///< The kart rotates along the backside of the halfpipe
        Frontside = 4, ///< The kart rotates along the frontside of the halfpipe
        Side720 = 5,   ///< The kart is performing a 720-degree side trick
    };

    KartHalfPipe();
    ~KartHalfPipe() override;

    void reset();
    void calc();
    void end(bool boost);

    /// @addr{0x80574108}
    /// @brief Gets the terminal velocity while mid-air from a half-pipe zipper
    /// @return The terminal velocity while mid-air from a half-pipe zipper, always `65.0f`
    [[nodiscard]] static consteval f32 TerminalVelocity() {
        return 65.0f;
    }

    /// @beginGetters

    /// @brief Gets whether the kart is currently touching a half-pipe zipper
    /// @return Whether the kart is currently touching a half-pipe zipper, @ref m_touchingZipper
    [[nodiscard]] bool touchingZipper() const {
        return m_touchingZipper;
    }

    /// @brief Gets the type of trick being performed (or -1 if no trick)
    /// @return The type of trick being performed (or -1 if no trick), @ref m_stunt
    [[nodiscard]] StuntType stunt() const {
        return m_stunt;
    }

    /// @brief Gets the trick input type
    /// @return The trick input type, @ref m_trick
    [[nodiscard]] System::Trick trick() const {
        return m_trick;
    }

    /// @brief Gets the rotation quaternion for the current state of a trick
    /// @return The rotation quaternion for the current state of a trick, @ref m_stuntRot
    [[nodiscard]] const EGG::Quatf &stuntRot() const {
        return m_stuntRot;
    }

    /// @brief Gets the rotation of the kart on the zipper before gaining airtime
    /// @return The rotation of the kart on the zipper before gaining airtime, @ref m_launchRot
    [[nodiscard]] const EGG::Quatf &launchRot() const {
        return m_launchRot;
    }

    /// @brief Gets the direction of rotation (1 - Counter-clockwise, -1 - Clockwise)
    /// @return The direction of rotation (1 - Counter-clockwise, -1 - Clockwise), @ref m_rotSign
    [[nodiscard]] f32 rotSign() const {
        return m_rotSign;
    }

    /// @brief Gets the rotation direction sign to use for an upcoming trick
    /// @return The rotation direction sign to use for an upcoming trick, @ref m_nextSign
    [[nodiscard]] f32 nextSign() const {
        return m_nextSign;
    }

    /// @brief Gets the number of frames remaining before the buffered trick input will be dropped
    /// @return The number of frames remaining before the buffered trick input will be dropped, @ref
    /// m_leniencyTimer
    [[nodiscard]] s16 leniencyTimer() const {
        return m_leniencyTimer;
    }

    /// @brief Gets how long the animation of an attempted trick would be
    /// @return How long the animation of an attempted trick would be, @ref m_attemptedTrickTimer
    [[nodiscard]] s32 attemptedTrickTimer() const {
        return m_attemptedTrickTimer;
    }

    /// @brief Gets the delay timer for applying a boost after landing from a zipper
    /// @return The delay timer for applying a boost after landing from a zipper, @ref
    /// m_landingBoostDelayTimer
    [[nodiscard]] s16 landingBoostDelayTimer() const {
        return m_landingBoostDelayTimer;
    }

    /// @brief Gets the position of the kart on the previous frame
    /// @return The position of the kart on the previous frame, @ref m_prevPos
    [[nodiscard]] const EGG::Vector3f &lastPos() const {
        return m_prevPos;
    }

    /// @endGetters

private:
    /// @brief Angle properties corresponding with the stunts
    struct StuntProperties {
        f32 initRotSpeed;   ///< The initial change in angle per frame
        f32 minRotSpeed;    ///< The minimum change in angle per frame
        f32 minDecayRate;   ///< The minimum rate at which the rotational speed decays per frame
        f32 decayRateDelta; ///< Amount subtracted from the current decay rate every frame
        f32 angleDecayThreshold; ///< The % threshold at which the rotational speed begins to decay
        f32 targetRot;           ///< Total angle to rotate for the stunt (in degrees)
    };

    /// @brief Stores the state of a trick's rotation
    /// @details Exposes an interface to select the properties of a trick and calculate the current
    /// rotation angle based on the properties. Once the angle decay threshold has been reached,
    /// begins decaying rotation towards the target rotation angle.
    struct StuntManager {
        f32 angle;                  ///< Accumulated rotation angle from the current trick
        f32 rotSpeed;               ///< Current change in angle per frame
        f32 decayRate;              ///< Current rate at which the rotational speed decays per frame
        StuntProperties properties; ///< Properties of the current trick's rotation

        void calcAngle();
        void setProperties(size_t idx);
    };

    void calcTrick();
    void calcTrickRot();
    void calcCollision(bool notAirborne);
    void activateTrick(s32 duration, System::Trick trick);

    bool m_touchingZipper;        ///< `true` if the kart is currently touching a half-pipe zipper
    s16 m_landingBoostDelayTimer; ///< Delay timer for applying a boost after landing from a zipper
    f32 m_nextSign;               ///< The rotation direction sign to use for an upcoming trick
    s32 m_attemptedTrickTimer; ///< When attempting a trick, tracks how long the animation would be
    EGG::Quatf m_launchRot;    ///< Rotation of the kart on the zipper before gaining airtime
    EGG::Vector3f m_prevPos;   ///< The position of the kart on the previous frame
    StuntType m_stunt;         ///< The type of trick being performed (or -1 if no trick)
    f32 m_rotSign;             ///< Direction of rotation (1 - Counter-clockwise, -1 - Clockwise)
    s16 m_leniencyTimer;       ///< Frames remaining before the buffered trick input will be dropped
    System::Trick m_trick;     ///< The trick input type
    EGG::Quatf m_stuntRot;     ///< The rotation quaternion for the current state of a trick
    StuntManager m_stuntManager; ///< Manages the current state of a trick's rotation
};

} // namespace Kart

} // namespace Kinoko
