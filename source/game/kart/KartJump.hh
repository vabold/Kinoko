#pragma once

#include "game/kart/KartObjectProxy.hh"

#include <egg/math/Quat.hh>

namespace Kinoko {

namespace System {

enum class Trick;

} // namespace System

namespace Kart {

/// @brief Determined by the KCL, represents the variation of the trick that is performed
/// @details This is also directly used to determine the duration of the trick boost.
enum class TrickVariant {
    StuntTrick = 0,      ///< The kart performs a small stunt (e.g. Luigi Circuit ramp)
    SingleFlipTrick = 1, ///< The kart performs one backflip (e.g. Bowser's Castle starting ramp)
    DoubleFlipTrick = 2, ///< The kart performs two backflips (e.g. Rainbow Road wavy road ramp)
};

/// @brief Represents the type of trick that is performed based on kart and player input
/// @details Some of these types are only available for bikes.
enum class TrickType {
    StuntTrickBasic = 0,    ///< A small up/down trick with kart/bike
    BikeFlipTrickNose = 1,  ///< An up trick with bike
    BikeFlipTrickTail = 2,  ///< A down trick with bike
    FlipTrickYLeft = 3,     ///< A left trick with kart/bike
    FlipTrickYRight = 4,    ///< A right trick with kart/bike
    KartFlipTrickZ = 5,     ///< An up/down trick with a kart
    BikeSideStuntTrick = 6, ///< A small side trick with a bike
};

/// @brief Manages trick inputs and state
/// @details Checks if the user is attempting to perform a trick, calculates rotation during the
/// trick, and applies the trick boost when the trick is completed. This class is NOT used when
/// tricking on zippers (see @ref KartHalfPipe).
class KartJump : protected KartObjectProxy {
public:
    /// @brief Describes the properties of a type of trick being performed
    struct TrickProperties {
        f32 initRotSpeed;       ///< The initial change in angle per frame
        f32 minRotSpeed;        ///< The minimum change in angle per frame
        f32 minDecayRate;       ///< The minimum decay rate
        f32 initDecayRateDelta; ///< Initial amount subtracted from the decay rate every frame
    };

    /// @brief Describes angle-related properties for the trick being performed
    struct AngleProperties {
        f32 maxAngle; ///< Maximum angle above horizontal for the kart's velocity direction
        f32 rotAngle; ///< Pitch correction applied at the start of the trick towards the max angle
    };

    KartJump(KartMove *move);
    ~KartJump() override;

    void reset();
    void tryStart(const EGG::Vector3f &left);
    void calc();
    void calcInput();
    void end();
    void setAngle(const EGG::Vector3f &left);

    /// @beginGetters

    /// @brief Gets whether the kart is currently in a trick resulting from a boost ramp
    /// @return The value of @ref m_boostRampTrick
    [[nodiscard]] bool isBoostRampEnabled() const {
        return m_boostRampTrick;
    }

    /// @brief Gets the type of trick currently being performed
    /// @return The type of trick currently being performed, @ref m_type
    [[nodiscard]] TrickType type() const {
        return m_type;
    }

    /// @brief Gets the variant of the trick currently being performed
    /// @return The variant of the trick currently being performed, @ref m_variant
    [[nodiscard]] TrickVariant variant() const {
        return m_variant;
    }

    /// @brief Gets the number of frames remaining until a boost can start after a trick
    /// @return The number of frames remaining until a boost can start after a trick, @ref
    /// m_trickDelay
    [[nodiscard]] s16 trickDelay() const {
        return m_trickDelay;
    }

    /// @brief Gets the trick controller input received from the player
    /// @return The trick controller input received from the player, @ref m_nextTrick
    [[nodiscard]] System::Trick nextTrick() const {
        return m_nextTrick;
    }

    /// @brief Gets the accumulated angle of rotation during the trick (in degrees)
    /// @return The accumulated angle of rotation during the trick (in degrees), @ref m_angle
    [[nodiscard]] f32 angle() const {
        return m_angle;
    }

    /// @brief Gets the target total rotation for the trick (in degrees)
    /// @return The target total rotation for the trick (in degrees), @ref m_targetAngle
    [[nodiscard]] f32 targetAngle() const {
        return m_targetAngle;
    }

    /// @brief Gets the current change in angle per frame (in degrees)
    /// @return The current change in angle per frame (in degrees), @ref m_rotSpeed
    [[nodiscard]] f32 rotSpeed() const {
        return m_rotSpeed;
    }

    /// @brief Gets the direction of rotation (1 - Counter-clockwise, -1 - Clockwise)
    /// @return The direction of rotation (1 - Counter-clockwise, -1 - Clockwise), @ref m_rotSign
    [[nodiscard]] f32 rotSign() const {
        return m_rotSign;
    }

    /// @brief Gets the decay factor for the kart's rotation speed during the trick
    /// @return The decay factor for the kart's rotation speed during the trick, @ref m_decayRate
    [[nodiscard]] f32 decayRate() const {
        return m_decayRate;
    }

    /// @brief Gets the amount subtracted from the decay rate every frame
    /// @return The amount subtracted from the decay rate every frame, @ref m_decayRateDelta
    [[nodiscard]] f32 decayRateDelta() const {
        return m_decayRateDelta;
    }

    /// @brief Gets the current rotation of the kart due to the trick
    /// @return The current rotation of the kart due to the trick, @ref m_rot
    [[nodiscard]] const EGG::Quatf &rot() const {
        return m_rot;
    }

    /// @brief Gets the number of frames remaining before the buffered trick input will be dropped
    /// @return The number of frames remaining before the buffered trick input will be dropped, @ref
    /// m_leniencyTimer
    [[nodiscard]] s16 leniencyTimer() const {
        return m_leniencyTimer;
    }

    /// @brief Gets the properties of the trick being performed
    /// @return The properties of the trick being performed, @ref m_properties
    [[nodiscard]] const TrickProperties &properties() const {
        return m_properties;
    }

    /// @endGetters

protected:
    virtual void calcRot();
    virtual void start(const EGG::Vector3f &left);
    virtual void init();

    void setupProperties();
    void calcAngle();

    TrickType m_type;             ///< The type of trick being performed
    TrickVariant m_variant;       ///< The KCL-based variant of the trick being performed
    System::Trick m_nextTrick;    ///< The trick controller input received from the player
    f32 m_rotSign;                ///< Direction of rotation (1 - Counter-clockwise, -1 - Clockwise)
    TrickProperties m_properties; ///< The properties of the trick being performed
    f32 m_angle;                  ///< Accumulated angle of rotation during the trick (in degrees)
    f32 m_rotSpeed;               ///< The current change in angle per frame (in degrees)
    f32 m_decayRate;              ///< Decay factor for the kart's rotation speed during the trick
    f32 m_decayRateDelta;         ///< Amount subtracted from the decay rate every frame
    f32 m_targetAngle;            ///< Target total rotation for the trick (in degrees)
    s16 m_trickDelay;             ///< Frames until a boost is allowed to start after a trick
    EGG::Quatf m_rot;             ///< The current rotation of the kart due to the trick
    KartMove *const m_move;       ///< Pointer to the @ref KartMove subsystem

private:
    [[nodiscard]] bool shouldIgnoreTrick() const;

    s16 m_leniencyTimer;   ///< Frames remaining before the buffered trick input will be dropped
    bool m_boostRampTrick; ///< `true` if in the middle of a trick from a boost ramp
};

/// @brief Specialization of @ref KartJump that calculates rotation differently for
/// bike-specific trick behavior
/// @copydetails KartJump
class KartJumpBike final : public KartJump {
public:
    KartJumpBike(KartMove *move);
    ~KartJumpBike() override;

private:
    void calcRot() override;
    void start(const EGG::Vector3f &left) override;
    void init() override;
};

} // namespace Kart

} // namespace Kinoko
