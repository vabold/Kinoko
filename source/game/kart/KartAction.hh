#pragma once

#include "game/kart/KartObjectProxy.hh"

#include <egg/math/Quat.hh>

namespace Kinoko::Kart {

/// @brief Represents an action applied to the kart due to a collision with an object
enum class Action {
    None = -1,         ///< No action is being applied to the kart
    SpinOnce = 0,      ///< The kart spins out, rotating once
    SpinTwice = 1,     ///< The kart spins out, rotating twice
    ForwardLaunch = 2, ///< The kart launches forward into the air and flips once
    AwayFlipOnce = 3,  ///< The kart launches away from the collision, flips once, and loses items
    AwayFlipTwice = 4, ///< The kart launches away from the collision, flips twice, and loses items
    Sideways = 5,      ///< The kart launches sideways into the air and flips once
    LaunchSpinLoseItem = 6, ///< The kart launches into the air, flips once, and loses its items
    ExplosionLoseItem = 7,  ///< The kart launches high into the air, and loses its items
    HighLaunchLoseItem = 8, ///< The kart launches high away from the collision, and loses its items
    FireSpin = 9,           ///< The kart spins out due to a fireball collision
    LongCrushLoseItem = 12, ///< The kart is crushed for 8 seconds and loses its items
    ShortCrushLoseItem = 14, ///< The kart is crushed for 4 seconds and loses its items
    SpinShrink = 15,         ///< The kart spins out and shrinks in size temporarily
    CrushRespawn = 16,       ///< The kart is crushed and respawns
    Max = 18,                ///< The maximum number of actions, used for array sizing
};

/// @brief Manages the state of a kart when affected by an action induced by an object collision
/// @details An action begins when another @ref Kart class calls @ref start(). Every frame an action
/// is active, @ref calc() will update the kart's position, rotation, etc. based on action-specific
/// logic. Once the action is complete, @ref calc() will call the associated end function and clear
/// the action.
class KartAction : private KartObjectProxy {
public:
    /// @brief Flags that represent the current state of the active action
    enum class eFlags {
        Landing = 0,    ///< The kart has reached the target rotation and is touching the ground
        FlipBounce = 2, ///< Set once the kart bounces off the floor in between flips
        Rotating = 3,   ///< Set while the kart is rotating due to the current action
        LandingFromFlip = 5, ///< Touching the ground after a large flip action
    };

    /// @brief A bitfield of @ref eFlags that represents the state of the current action
    typedef EGG::TBitFlag<u32, eFlags> Flags;

    KartAction();
    ~KartAction() override;

    void init();
    void calc();
    void calcVehicleSpeed();
    bool start(Action action);

    /// @beginSetters

    /// @brief Sets the hit depth for the current action
    /// @param hitDepth The new hit depth vector
    void setHitDepth(const EGG::Vector3f &hitDepth) {
        m_hitDepth = hitDepth;
    }

    /// @brief Sets the velocity for the current action
    /// @param v The new velocity vector
    void setVelocity(const EGG::Vector3f &v) {
        m_velocity = v;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Gets the flags for the current state of the active action
    /// @return The current flags for the active action
    [[nodiscard]] const Flags &flags() const {
        return m_flags;
    }

    /// @brief Gets the current action being applied to the kart
    /// @return The current action being applied to the kart, @ref m_currentAction
    [[nodiscard]] Action currentAction() const {
        return m_currentAction;
    }

    /// @brief Gets the number of frames elapsed since the current action started
    /// @return The number of frames elapsed since the current action started, @ref m_frame
    [[nodiscard]] u32 frame() const {
        return m_frame;
    }

    /// @brief Gets the current action's priority
    /// @return The current action's priority, @ref m_priority
    [[nodiscard]] s16 priority() const {
        return m_priority;
    }

    /// @brief Gets the total frame duration of the current crush action
    /// @return The total frame duration of the current crush action, @ref m_crushActionDuration
    [[nodiscard]] u32 crushActionDuration() const {
        return m_crushActionDuration;
    }

    /// @brief Gets the accumulated rotation angle of the current spinout or launch
    /// @return The accumulated rotation angle of the current spinout or launch, @ref m_rotAngle
    [[nodiscard]] f32 rotAngle() const {
        return m_rotAngle;
    }

    /// @brief Gets the current per-frame increment to @ref m_rotAngle
    /// @return The current per-frame increment to @ref m_rotAngle, @ref m_rotAngVel
    [[nodiscard]] f32 rotAngVel() const {
        return m_rotAngVel;
    }

    /// @brief Gets the angle at which @ref m_rotAngle stops increasing
    /// @return The angle at which @ref m_rotAngle stops increasing, @ref m_finalRotAngle
    [[nodiscard]] f32 finalRotAngle() const {
        return m_finalRotAngle;
    }

    /// @brief Gets the incremental rotation quaternion applied to the kart
    /// @return The incremental rotation quaternion applied to the kart, @ref m_rotation
    [[nodiscard]] const EGG::Quatf &rotation() const {
        return m_rotation;
    }

    /// @brief Gets the axis that the kart rotates around during launch actions
    /// @return The axis that the kart rotates around during launch actions, @ref m_rotAxis
    [[nodiscard]] const EGG::Vector3f &rotAxis() const {
        return m_rotAxis;
    }

    /// @brief Gets the rotation direction (`1.0f` if counter-clockwise, `-1.0f` if clockwise)
    /// @return The rotation direction (`1.0f` if counter-clockwise, `-1.0f` if clockwise), @ref
    /// m_rotationSide
    [[nodiscard]] f32 rotationSide() const {
        return m_rotationSide;
    }

    /// @brief Gets the rate that decays @ref m_rotAngVel each frame past the slowdown threshold
    /// @return The rate that decays @ref m_rotAngVel each frame past the slowdown threshold, @ref
    /// m_decayRate
    [[nodiscard]] f32 decayRate() const {
        return m_decayRate;
    }

    /// @brief Gets the amount subtracted from @ref m_decayRate past the slowdown threshold
    /// @return The amount subtracted from @ref m_decayRate past the slowdown threshold, @ref
    /// m_decayRateDelta
    [[nodiscard]] f32 decayRateDelta() const {
        return m_decayRateDelta;
    }

    /// @brief Gets the current pitch of the kart during a large flip action
    /// @return The current pitch of the kart during a large flip action, @ref m_pitch
    [[nodiscard]] f32 pitch() const {
        return m_pitch;
    }

    /// @brief Gets the current per-frame rate at which the kart's pitch changes
    /// @return The current per-frame rate at which the kart's pitch changes, @ref m_pitchRotVel
    [[nodiscard]] f32 pitchRotVel() const {
        return m_pitchRotVel;
    }

    /// @brief Gets the cumulative pitch traveled so far
    /// @return The cumulative pitch traveled so far, @ref m_pitchTraveled
    [[nodiscard]] f32 pitchTraveled() const {
        return m_pitchTraveled;
    }

    /// @brief Gets the wobble cycle phase that affects side-to-side rotation mid-flip
    /// @return The wobble cycle phase that affects side-to-side rotation mid-flip, @ref
    /// m_wobblePhase
    [[nodiscard]] f32 wobblePhase() const {
        return m_wobblePhase;
    }

    /// @brief Gets the number of frames elapsed in the post-bounce phase of a large flip action
    /// @return The number of frames elapsed in the post-bounce phase of a large flip action, @ref
    /// m_flipBounceFrames
    [[nodiscard]] u16 flipBounceFrames() const {
        return m_flipBounceFrames;
    }

    /// @brief Gets the rotation that @ref calcLanding() waits for before allowing landing
    /// @return The rotation that @ref calcLanding() waits for before allowing landing, @ref
    /// m_landingRotAngle
    [[nodiscard]] f32 landingRotAngle() const {
        return m_landingRotAngle;
    }

    /// @brief Gets the number of frames elapsed since the start of a ground-start double flip
    /// @return The number of frames elapsed since the start of a ground-start double flip, @ref
    /// m_groundStartLaunchTimer
    [[nodiscard]] s32 groundStartLaunchTimer() const {
        return m_groundStartLaunchTimer;
    }

    /// @brief Gets the direction that the kart is launched towards
    /// @return The direction that the kart is launched towards, @ref m_launchDir
    [[nodiscard]] const EGG::Vector3f &launchDir() const {
        return m_launchDir;
    }

    /// @brief Gets the depth of the collision that caused a launch action to start
    /// @return The depth of the collision that caused a launch action to start, @ref m_hitDepth
    [[nodiscard]] const EGG::Vector3f &hitDepth() const {
        return m_hitDepth;
    }

    /// @brief Gets the velocity of the colliding object
    /// @return The velocity of the colliding object, @ref m_velocity
    [[nodiscard]] const EGG::Vector3f &colliderVelocity() const {
        return m_velocity;
    }

    /// @brief Gets the smoothed up vector of the kart
    /// @return The smoothed up vector of the kart, @ref m_up
    [[nodiscard]] const EGG::Vector3f &up() const {
        return m_up;
    }

    /// @endGetters

private:
    /// @brief Parameters specific to an action ID
    struct ActionParams {
        f32 startSpeedMult; ///< Multiplier applied to the kart's speed at the start of the action
        f32 calcSpeedMult;  ///< Decays the kart's speed every frame while the action is active
        s16 priority;       ///< Determines if other actions can start while this action is active
    };

    /// @brief Parameters that control the rotation of the kart during certain actions
    struct RotationParams {
        f32 initRotSpeed; ///< Initial rotation speed when starting the action
        f32 minRotSpeed;  ///< Minimum speed to clamp rotation to once it decays near end of action
        f32 minDecayRate; ///< Floor for @ref m_decayRate
        f32 decayRateDelta;    ///< Per-frame decrease of @ref m_decayRate
        f32 slowdownThreshold; ///< The % of total rotation at which to begin slowing the rotation
        f32 finalAngle;        ///< The total rotation angle to reach before the action ends
    };

    /// @brief Function pointer type for a function that should run when entering an action
    /// @note The player index sent into StartActionFunc is assumed to be cosmetic, so we do not
    /// implement it here.
    typedef void (KartAction::*StartActionFunc)();

    /// @brief Function pointer type for a function that should run every frame while in an action
    typedef bool (KartAction::*CalcActionFunc)();

    /// @brief Function pointer type for a function that should run once an action has ended
    /// @param newActionStarting Whether or not this action ended because a higher priority action
    /// is now starting
    typedef void (KartAction::*EndActionFunc)(bool newActionStarting);

    void startRotation(size_t idx);
    void setRotation(size_t idx);
    void startLaunch(f32 extVelScalar, f32 extVelKart, f32 extVelBike, f32 numRotations,
            u32 dirType);

    bool calcCurrentAction();
    void calcEndAction(bool newActionStarting);

    void calcSideFromHitDepth();
    void calcSideFromHitDepthAndTranslation();
    bool calcRotation();
    void calcUp();
    void calcLanding();
    void activateCrush(u16 timer);
    void applyStartSpeed();
    void end();

    /* ================================ *
     *     START FUNCTIONS
     * ================================ */

    void startSpinTwice();
    void startSmallLaunch();
    void startActionAwayFlipOnce();
    void startActionAwayFlipTwice();
    void startActionSideways();
    void startLargeFlipAction();
    void startFireSpin();
    void startLongPressAction();
    void startShortPressAction();
    void startSpinShrinkAction();

    /* ================================ *
     *     CALC FUNCTIONS
     * ================================ */

    bool calcSpin();
    bool calcLaunchAction();
    bool calcActionAwayFlipTwice();
    bool calcLargeFlipAction();
    bool calcPressAction();

    /* ================================ *
     *     END FUNCTIONS
     * ================================ */

    void endSpin(bool newActionStarting);
    void endLaunchAction(bool newActionStarting);

    EGG::Vector3f m_launchDir; ///< Direction that the kart is launched towards
    Action m_currentAction;    ///< The current action being applied to the kart
    f32 m_rotationSide;        ///< `1.0f` if counter-clockwise, `-1.0f` if clockwise
    f32 m_landingRotAngle;     ///< Rotation @ref calcLanding() waits for before allowing landing
    EGG::Vector3f m_hitDepth;  ///< The depth of the collision that caused a launch action to start
    EGG::Vector3f m_rotAxis;   ///< The axis that the kart rotates around during launch actions
    EGG::Vector3f m_velocity;  ///< Velocity of the colliding object
    f32 m_pitchRotVel;         ///< The current per-frame rate at which the kart's pitch changes
    f32 m_pitch;               ///< The current pitch of the kart during a large flip action
    f32 m_pitchTraveled;       ///< Cumulative pitch traveled so far
    f32 m_wobblePhase;         ///< Wobble cycle phase that affects side-to-side rotation mid-flip
    s32 m_groundStartLaunchTimer; ///< Frames elapsed since the start of a ground-start double flip
    StartActionFunc m_onStart;    ///< Function that runs when the current action starts
    CalcActionFunc m_onCalc;      ///< Function that runs every frame for the current action
    EndActionFunc m_onEnd;        ///< Function that runs when the current action ends
    EGG::Quatf m_rotation;        ///< Incremental rotation quaternion applies to the kart
    const ActionParams *m_actionParams; ///< Pointer to the parameters for the current action
    u32 m_frame;               ///< Number of frames elapsed since the current action started
    u32 m_crushActionDuration; ///< Total frame duration of the current crush action
    Flags m_flags;             ///< Bit flags that represent the current state of the active action
    f32 m_rotAngle;            ///< Accumulated rotation angle of the current spinout or launch
    f32 m_rotAngVel;           ///< The current per-frame increment to @ref m_rotAngle
    f32 m_decayRate;           ///< Decays @ref m_rotAngVel each frame past the slowdown threshold
    f32 m_decayRateDelta;      ///< Subtracted from @ref m_decayRate past the slowdown threshold
    f32 m_finalRotAngle;       ///< Angle at which @ref m_rotAngle stops increasing
    const RotationParams *m_rotationParams; ///< Params for the current spinout or small launch
    EGG::Vector3f m_up;                     ///< Smoothed up vector of the kart
    u16 m_flipBounceFrames; ///< Frames elapsed in the post-bounce phase of a large flip action
    s16 m_priority; ///< Current action's priority. Only higher priority actions can interrupt it.

    /* ================================ *
     *     ACTION TABLES
     * ================================ */

    /// @brief The maximum number of actions, used for array sizing
    static constexpr size_t MAX_ACTION = static_cast<size_t>(Action::Max);

    /// @addr{0x808B4C58}
    /// @brief Parameters for each action, indexed by the Action enum
    static constexpr std::array<ActionParams, MAX_ACTION> ACTION_PARAMS = {{
            {0.98f, 0.98f, 1}, ///< @ref Action::SpinOnce
            {0.98f, 0.98f, 2}, ///< @ref Action::SpinTwice
            {0.96f, 0.96f, 4}, ///< @ref Action::ForwardLaunch
            {0.0f, 0.96f, 4},  ///< @ref Action::AwayFlipOnce
            {0.0f, 0.98f, 4},  ///< @ref Action::AwayFlipTwice
            {0.0f, 0.96f, 4},  ///< @ref Action::Sideways
            {0.0f, 0.96f, 4},  ///< @ref Action::LaunchSpinLoseItem
            {0.0f, 0.0f, 6},   ///< @ref Action::ExplosionLoseItem
            {0.0f, 0.99f, 6},  ///< @ref Action::HighLaunchLoseItem
            {0.98f, 0.98f, 3}, ///< @ref Action::FireSpin
            {0.98f, 0.98f, 3}, ///< Unused in Kinoko
            {1.0f, 1.0f, 5},   ///< Unused in Kinoko
            {0.0f, 0.0f, 3},   ///< @ref Action::LongCrushLoseItem
            {0.0f, 0.0f, 3},   ///< Unused in Kinoko
            {0.0f, 0.0f, 3},   ///< @ref Action::ShortCrushLoseItem
            {0.98f, 0.98f, 3}, ///< @ref Action::SpinShrink
            {0.0f, 0.0f, 3},   ///< @ref Action::CrushRespawn
            {0.98f, 0.98f, 3}, ///< Unused in Kinoko
    }};

    /// @addr{0x80891550}
    /// @brief Rotation parameters for spinout and small launch actions
    /// @details The first three entries are for spinout actions, and the last two are for small
    /// launch actions.
    static constexpr std::array<RotationParams, 5> ROTATION_PARAMS = {{
            {10.0f, 1.5f, 0.9f, 0.005f, 0.6f, 360.0f},
            {11.0f, 1.5f, 0.9f, 0.0028f, 0.7f, 720.0f},
            {11.0f, 1.5f, 0.9f, 0.0028f, 0.8f, 1080.0f},
            {7.0f, 1.5f, 0.9f, 0.005f, 0.6f, 450.0f},
            {9.0f, 1.5f, 0.9f, 0.0028f, 0.7f, 810.0f},
    }};

    /// @addr{0x808B4D40}
    /// @brief Function pointers for each action's start function, indexed by the Action enum
    static constexpr std::array<StartActionFunc, MAX_ACTION> ON_START = {{
            nullptr,                               ///< @ref Action::SpinOnce
            &KartAction::startSpinTwice,           ///< @ref Action::SpinTwice
            &KartAction::startSmallLaunch,         ///< @ref Action::ForwardLaunch
            &KartAction::startActionAwayFlipOnce,  ///< @ref Action::AwayFlipOnce
            &KartAction::startActionAwayFlipTwice, ///< @ref Action::AwayFlipTwice
            &KartAction::startActionSideways,      ///< @ref Action::Sideways
            nullptr,                               ///< @ref Action::LaunchSpinLoseItem
            &KartAction::startLargeFlipAction,     ///< @ref Action::ExplosionLoseItem
            &KartAction::startLargeFlipAction,     ///< @ref Action::HighLaunchLoseItem
            &KartAction::startFireSpin,            ///< @ref Action::FireSpin
            nullptr,                               ///< Unused in Kinoko
            nullptr,                               ///< Unused in Kinoko
            &KartAction::startLongPressAction,     ///< @ref Action::LongCrushLoseItem
            nullptr,                               ///< Unused in Kinoko
            &KartAction::startShortPressAction,    ///< @ref Action::ShortCrushLoseItem
            &KartAction::startSpinShrinkAction,    ///< @ref Action::SpinShrink
            nullptr,                               ///< @ref Action::CrushRespawn
            nullptr,                               ///< Unused in Kinoko
    }};

    /// @addr{0x808B4E18}
    /// @brief Pointers for each action's per-frame calc function, indexed by the Action enum
    static constexpr std::array<CalcActionFunc, MAX_ACTION> ON_CALC = {{
            nullptr,                              ///< @ref Action::SpinOnce
            &KartAction::calcSpin,                ///< @ref Action::SpinTwice
            &KartAction::calcLaunchAction,        ///< @ref Action::ForwardLaunch
            &KartAction::calcLaunchAction,        ///< @ref Action::AwayFlipOnce
            &KartAction::calcActionAwayFlipTwice, ///< @ref Action::AwayFlipTwice
            &KartAction::calcLaunchAction,        ///< @ref Action::Sideways
            nullptr,                              ///< @ref Action::LaunchSpinLoseItem
            &KartAction::calcLargeFlipAction,     ///< @ref Action::ExplosionLoseItem
            &KartAction::calcLargeFlipAction,     ///< @ref Action::HighLaunchLoseItem
            &KartAction::calcSpin,                ///< @ref Action::FireSpin
            nullptr,                              ///< Unused in Kinoko
            nullptr,                              ///< Unused in Kinoko
            &KartAction::calcPressAction,         ///< @ref Action::LongCrushLoseItem
            nullptr,                              ///< Unused in Kinoko
            &KartAction::calcPressAction,         ///< @ref Action::ShortCrushLoseItem
            &KartAction::calcSpin,                ///< @ref Action::SpinShrink
            nullptr,                              ///< @ref Action::CrushRespawn
            nullptr,                              ///< Unused in Kinoko
    }};

    /// @addr{0x808B4EF0}
    /// @brief Function pointers for each action's end function, indexed by the Action enum
    static constexpr std::array<EndActionFunc, MAX_ACTION> ON_END = {{
            nullptr,                      ///< @ref Action::SpinOnce
            &KartAction::endSpin,         ///< @ref Action::SpinTwice
            &KartAction::endLaunchAction, ///< @ref Action::ForwardLaunch
            &KartAction::endLaunchAction, ///< @ref Action::AwayFlipOnce
            &KartAction::endLaunchAction, ///< @ref Action::AwayFlipTwice
            &KartAction::endLaunchAction, ///< @ref Action::Sideways
            nullptr,                      ///< @ref Action::LaunchSpinLoseItem
            nullptr,                      ///< @ref Action::ExplosionLoseItem
            nullptr,                      ///< @ref Action::HighLaunchLoseItem
            &KartAction::endSpin,         ///< @ref Action::FireSpin
            nullptr,                      ///< Unused in Kinoko
            nullptr,                      ///< Unused in Kinoko
            nullptr,                      ///< @ref Action::LongCrushLoseItem
            nullptr,                      ///< Unused in Kinoko
            nullptr,                      ///< @ref Action::ShortCrushLoseItem
            &KartAction::endSpin,         ///< @ref Action::SpinShrink
            nullptr,                      ///< @ref Action::CrushRespawn
            nullptr,                      ///< Unused in Kinoko
    }};
};

} // namespace Kinoko::Kart
