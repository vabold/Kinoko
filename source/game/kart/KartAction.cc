#include "KartAction.hh"

#include "game/kart/KartDynamics.hh"
#include "game/kart/KartMove.hh"
#include "game/kart/KartPhysics.hh"
#include "game/kart/KartState.hh"

#include "game/item/ItemDirector.hh"
#include "game/item/KartItem.hh"

#include <egg/math/Math.hh>

namespace Kinoko::Kart {

/// @addr{0x805672CC}
/// @brief Constructor
/// @details Initializes @ref m_currentAction to @ref Action::None, @ref m_hitDepth to zero, and
/// @ref m_velocity to the forward vector. Sets @ref m_onStart, @ref m_onCalc, @ref m_onEnd,
/// @ref m_actionParams, and @ref m_rotationParams all to `nullptr`. Finally, initializes @ref
/// m_priority to zero.
KartAction::KartAction()
    : m_currentAction(Action::None),
      m_hitDepth(EGG::Vector3f::zero),
      m_velocity(EGG::Vector3f::ez),
      m_onStart(nullptr),
      m_onCalc(nullptr),
      m_onEnd(nullptr),
      m_actionParams(nullptr),
      m_rotationParams(nullptr),
      m_priority(0) {}

/// @addr{0x8056A1A8}
/// @brief Default virtual destructor
KartAction::~KartAction() = default;

/// @addr{0x8056739C}
/// @brief Resets the current action and clears all flags
/// @details Sets @ref m_currentAction to @ref Action::None and clears all bits in @ref m_flags.
void KartAction::init() {
    m_currentAction = Action::None;
    m_flags.makeAllZero();
}

/// @addr{0x805673B0}
/// @brief Every frame, evaluates the current action (if any) and checks if it has ended
/// @details If there is no current action or if it has no @ref m_onCalc function, then early
/// returns. If the action has ended, calls @ref calcEndAction().
void KartAction::calc() {
    if (m_currentAction == Action::None || !m_onCalc) {
        return;
    }

    if (calcCurrentAction()) {
        calcEndAction(false);
    }
}

/// @addr{0x80567CE4}
/// @brief Decays the kart's speed based off of the current action's speed multiplier
void KartAction::calcVehicleSpeed() {
    move()->setSpeed(m_actionParams->calcSpeedMult * speed());
}

/// @addr{0x805675DC}
/// @brief Starts an action
/// @param action The action to start
/// @return Whether or not the action was started
/// @details Skips all actions if the player is in a cannon or is respawning. Modifies certain
/// actions if the player is on a zipper. Checks the priority of the current action and the new
/// action to determine if the new action can be started. If so, ends the current action. Then, sets
/// the current action's params and function pointers, and calls the start function for the new
/// action.
bool KartAction::start(Action action) {
    ASSERT(action != Action::None);

    auto &status = KartObjectProxy::status();

    if (status.onBit(eStatus::InRespawn, eStatus::AfterRespawn, eStatus::BeforeRespawn,
                eStatus::InCannon)) {
        return false;
    }

    if (status.onBit(eStatus::ZipperStick)) {
        switch (action) {
        case Action::ForwardLaunch:
        case Action::AwayFlipOnce:
        case Action::AwayFlipTwice:
        case Action::Sideways:
        case Action::LaunchSpinLoseItem:
            action = Action::SpinTwice;
            break;
        default:
            break;
        }
    }

    size_t actionIdx = static_cast<size_t>(action);

    if (m_currentAction != Action::None && ACTION_PARAMS[actionIdx].priority <= m_priority) {
        return false;
    }

    calcEndAction(true);
    m_currentAction = action;
    m_actionParams = &ACTION_PARAMS[actionIdx];
    m_priority = m_actionParams->priority;
    m_onStart = ON_START[actionIdx];
    m_onCalc = ON_CALC[actionIdx];
    m_onEnd = ON_END[actionIdx];
    status.setBit(eStatus::InAction);
    m_frame = 0;
    m_flags.makeAllZero();
    m_up = move()->up();
    move()->clear();

    applyStartSpeed();

    if (m_onStart) {
        (this->*m_onStart)();
    }

    return true;
}

/// @addr{0x80567D3C}
/// @brief Initializes rotation parameters when a spinout action begins
/// @param idx The index for the rotation parameters
/// @details Resets @ref m_rotation to the identity quaternion. Gets the kart's direction from @ref
/// KartMove::dir(). If the kart's speed is negative, the direction used is inverted. Then,
/// calculates the rotation side based on this direction. Finally, sets the rotation using @ref
/// setRotation() and sets the @ref eFlags::Rotating flag in @ref m_flags.
/// @warning The parameter is supposed to be an enum, but we discard it.
/// This results in the arguments being off-by-one. Beware of zero!
void KartAction::startRotation(size_t idx) {
    m_rotation = EGG::Quatf::ident;

    EGG::Vector3f dir = move()->dir();
    if (speed() < 0.0f) {
        dir = -dir;
    }

    m_rotationSide = dir.cross(bodyForward()).dot(bodyUp()) > 0.0f ? 1.0f : -1.0f;
    setRotation(idx);
    m_flags.setBit(eFlags::Rotating);
}

/// @addr{0x80569DB4}
/// @brief Sets the rotation parameters for the current action
/// @param idx The index of the rotation parameters to use
/// @details Indices 0-2 correspond to a spinout whereas indices 3 and 4 correspond to a launch.
void KartAction::setRotation(size_t idx) {
    ASSERT(idx - 1 < ROTATION_PARAMS.size());
    m_rotationParams = &ROTATION_PARAMS[--idx];

    m_finalRotAngle = m_rotationParams->finalAngle;
    m_rotAngVel = m_rotationParams->initRotSpeed;
    m_decayRateDelta = m_rotationParams->decayRateDelta;
    m_rotAngle = 0.0f;
    m_decayRate = 1.0f;
}

/// @addr{0x80568794}
/// @brief Called when the kart is launched into the air
/// @param extVelScalar Scalar applied to the launch direction to calculate the external velocity
/// @param extVelKart The upwards external velocity to apply to the kart if it is a kart
/// @param extVelBike The upwards external velocity to apply to the kart if it is a bike
/// @param numRotations The number of rotations to perform while in the air
/// @param dirType Determines how to calculate the launch direction and external velocity (0 =
/// Forward, 1 = Away from the hit depth, 2 = Away from the hit depth and biased by the colliding
/// object's velocity)
/// @details Calculates the target rotation, axis of rotation, launch direction, and external
/// velocity to apply to the kart.
void KartAction::startLaunch(f32 extVelScalar, f32 extVelKart, f32 extVelBike, f32 numRotations,
        u32 dirType) {
    m_landingRotAngle = 360.0f * numRotations;

    EGG::Vector3f newExtVel = EGG::Vector3f::zero;
    newExtVel.y = isBike() ? extVelBike : extVelKart;

    if (dirType == 0) {
        m_hitDepth = move()->dir();
        calcSideFromHitDepth();
    } else if (dirType == 1) {
        calcSideFromHitDepth();
        newExtVel += extVelScalar * m_launchDir;
    } else if (dirType == 2) {
        calcSideFromHitDepthAndTranslation();
        newExtVel += extVelScalar * m_launchDir;
    }

    setRotation(static_cast<size_t>(numRotations + 3.0f));
    m_groundStartLaunchTimer = 0;
    m_rotAxis = move()->smoothedUp().cross(m_launchDir);

    dynamics()->setExtVel(extVel() + newExtVel);
}

/// @addr{0x80567A54}
/// @brief Executes a frame of the current action
/// @return Whether or not the action should end
/// @details Increments @ref m_frame and calls @ref m_onCalc.
bool KartAction::calcCurrentAction() {
    ++m_frame;
    return (this->*m_onCalc)();
}

/// @addr{0x80567A88}
/// @brief Runs the end function for the current action, if any, and resets the current action
/// @param newActionStarting `true` if this action ended because a higher priority action is
/// starting
/// @details Does nothing if @ref m_currentAction is @ref Action::None. If an end function is set
/// for the current action, it is called with `newActionStarting` as the argument. Finally, @ref
/// end() is called to reset the action.
void KartAction::calcEndAction(bool newActionStarting) {
    if (m_currentAction == Action::None) {
        return;
    }

    if (m_onEnd) {
        (this->*m_onEnd)(newActionStarting);
    }

    end();
}

/// @addr{0x80569AE8}
/// @brief Computes @ref m_launchDir from @ref m_hitDepth, projected onto the plane perpendicular
/// to the kart's smoothed up vector
void KartAction::calcSideFromHitDepth() {
    m_hitDepth.normalise();
    m_launchDir = m_hitDepth.perpInPlane(move()->smoothedUp(), true);

    if (m_launchDir.squaredLength() <= std::numeric_limits<f32>::epsilon()) {
        m_launchDir = EGG::Vector3f::ey;
    }
}

/// @addr{0x80569B94}
/// @brief Computes @ref m_launchDir like @ref calcSideFromHitDepth(), but biased by the colliding
/// object's @ref m_velocity to pick which side of the kart it hit
void KartAction::calcSideFromHitDepthAndTranslation() {
    calcSideFromHitDepth();

    EGG::Vector3f cross = m_velocity.cross(m_launchDir);
    f32 sign = (cross.y > 0.0f) ? 1.0f : -1.0f;

    EGG::Vector3f worldSide = EGG::Vector3f::ey.cross(m_velocity);
    worldSide.normalise();

    m_launchDir = worldSide.perpInPlane(move()->smoothedUp(), true);

    if (m_launchDir.squaredLength() > std::numeric_limits<f32>::epsilon()) {
        m_launchDir *= sign;
    } else {
        m_launchDir = EGG::Vector3f::ey;
    }
}

/// @addr{0x80569DFC}
/// @brief Runs every frame while a spinout or small launch action is active
/// @return `true` if the rotation has reached @ref m_finalRotAngle, `false` otherwise
/// @details Advances @ref m_rotAngle by @ref m_rotAngVel. Decays the rotation speed after reaching
/// the action's slowdown threshold.
bool KartAction::calcRotation() {
    if (!m_rotationParams) {
        return false;
    }

    // Slow the rotation down as we approach the end of the rotation
    if (m_rotAngle > m_finalRotAngle * m_rotationParams->slowdownThreshold) {
        m_rotAngVel *= m_decayRate;
        if (m_rotationParams->minRotSpeed > m_rotAngVel) {
            m_rotAngVel = m_rotationParams->minRotSpeed;
        }

        m_decayRate -= m_decayRateDelta;
        if (m_rotationParams->minDecayRate > m_decayRate) {
            m_decayRate = m_rotationParams->minDecayRate;
        }
    }

    m_rotAngle += m_rotAngVel;
    if (m_finalRotAngle < m_rotAngle) {
        m_rotAngle = m_finalRotAngle;
        return true;
    }

    return false;
}

/// @addr{0x80569E9C}
/// @brief Interpolates the smoothed up vector based off the kart's current up vector
/// @details Uses an interpolation rate of `0.3f` to gradually bring @ref m_up towards @ref
/// KartMove::m_up.
void KartAction::calcUp() {
    constexpr f32 UP_INTERP_RATE = 0.3f;

    m_up += (move()->up() - m_up) * UP_INTERP_RATE;
    m_up.normalise();
}

/// @brief Checks if the kart is landing from a launch and decays the kart's rotation if so
/// @details Early returns if @ref m_rotAngle has not yet reached @ref m_landingRotAngle or if the
/// kart is not touching the ground. Otherwise, sets the @ref eFlags::Landing bit in @ref m_flags.
/// If the vehicle is a kart and not a bike, then it disables the force upright behavior via @ref
/// KartDynamics::setForceUpright(). Finally, it applies a decaying extra rotation to the kart via
/// @ref KartPhysics::composeDecayingExtraRot().
void KartAction::calcLanding() {
    if (m_rotAngle < m_landingRotAngle || status().offBit(eStatus::TouchingGround)) {
        return;
    }

    m_flags.setBit(eFlags::Landing);

    if (!isBike()) {
        dynamics()->setForceUpright(false);
    }

    physics()->composeDecayingExtraRot(m_rotation);
}

/// @addr{0x805696CC}
/// @brief Activates the kart's crush state for a given duration and clears the player's items
/// @param timer How long the kart remains crushed after the action ends
void KartAction::activateCrush(u16 timer) {
    move()->activateCrush(m_crushActionDuration + timer);
    Item::ItemDirector::Instance()->kartItem(0).clear();
}

/// @addr{0x80567C68}
/// @brief Applies the initial start speed multiplier to the kart for the action that just started
/// @details Applies the initial start speed multiplier (@ref ActionParams::startSpeedMult) to the
/// kart's speed. If the multiplier is zero, the kart's drift is cleared via @ref
/// KartMove::clearDrift().
void KartAction::applyStartSpeed() {
    move()->setSpeed(m_actionParams->startSpeedMult * speed());
    if (m_actionParams->startSpeedMult == 0.0f) {
        move()->clearDrift();
    }
}

/// @addr{0x80567B98}
/// @brief Runs when an action ends, resetting the current action and clearing all flags
/// @details Clears the @ref eStatus::InAction and @ref eStatus::LargeFlipHit @ref Status flags.
/// Calls @ref KartDynamics::setForceUpright() to ensure the kart is upright. Resets @ref
/// m_currentAction to @ref Action::None. Resets @ref m_priority to zero and clears all bits in @ref
/// m_flags.
void KartAction::end() {
    status().resetBit(eStatus::InAction, eStatus::LargeFlipHit);
    dynamics()->setForceUpright(true);

    m_currentAction = Action::None;
    m_priority = 0;
    m_flags.makeAllZero();
}

/* ================================ *
 *     START FUNCTIONS
 * ================================ */

/// @addr{0x80567FB4}
/// @brief Called when the kart begins to spin out and rotates 720 degrees
/// @details Calls @ref startRotation() to initiate the spin rotation.
void KartAction::startSpinTwice() {
    startRotation(2);
}

/// @addr{0x8056865C}
/// @brief Starts a small launch action
/// @details The kart launches in the air and flips forward once.
void KartAction::startSmallLaunch() {
    constexpr f32 EXT_VEL_SCALAR = 0.0f;
    constexpr f32 EXT_VEL_KART = 30.0f;
    constexpr f32 EXT_VEL_BIKE = 30.0f;
    constexpr f32 NUM_ROTATIONS = 1.0f;

    startLaunch(EXT_VEL_SCALAR, EXT_VEL_KART, EXT_VEL_BIKE, NUM_ROTATIONS, 0);
}

/// @addr{0x80568718}
/// @brief Starts a small launch action with one flip away from the object
/// @details The kart launches in the air away from the colliding object and flips once. The kart
/// also loses its items.
void KartAction::startActionAwayFlipOnce() {
    constexpr f32 EXT_VEL_SCALAR = 25.0f;
    constexpr f32 EXT_VEL_KART = 30.0f;
    constexpr f32 EXT_VEL_BIKE = 30.0f;
    constexpr f32 NUM_ROTATIONS = 1.0f;

    startLaunch(EXT_VEL_SCALAR, EXT_VEL_KART, EXT_VEL_BIKE, NUM_ROTATIONS, 1);
    Item::ItemDirector::Instance()->kartItem(0).clear();
}

/// @addr{0x80568CB8}
/// @brief Starts a small launch action with two flips away from the object
/// @details The kart launches in the air away from the colliding object and flips twice. The kart
/// also loses its items.
void KartAction::startActionAwayFlipTwice() {
    constexpr f32 EXT_VEL_SCALAR = 25.0f;
    constexpr f32 EXT_VEL_KART = 30.0f;
    constexpr f32 EXT_VEL_BIKE = 30.0f;
    constexpr f32 NUM_ROTATIONS = 2.0f;

    startLaunch(EXT_VEL_SCALAR, EXT_VEL_KART, EXT_VEL_BIKE, NUM_ROTATIONS, 1);
    Item::ItemDirector::Instance()->kartItem(0).clear();
}

/// @addr{0x80568FA4}
/// @brief Starts a small launch action with one flip sideways
/// @details The kart launches in the air to the side and flips once. The side the kart flips
/// towards depends on which side of the kart was hit by the colliding object.
void KartAction::startActionSideways() {
    constexpr f32 EXT_VEL_SCALAR = 13.0f;
    constexpr f32 EXT_VEL_KART = 40.0f;
    constexpr f32 EXT_VEL_BIKE = 45.0f;
    constexpr f32 NUM_ROTATIONS = 1.0f;

    startLaunch(EXT_VEL_SCALAR, EXT_VEL_KART, EXT_VEL_BIKE, NUM_ROTATIONS, 2);
}

/// @addr{0x805690A0}
/// @brief Starts a large launch action
/// @details The kart launches high into the air with an initial velocity of `60.0f` and flips
/// twice. If the action is @ref Action::HighLaunchLoseItem, then the kart launches away from the
/// colliding object, otherwise it launches straight up. The kart also loses its items. Resets @ref
/// m_pitchTraveled, @ref m_pitch, @ref m_wobblePhase, and @ref m_flipBounceFrames to zero. Sets
/// @ref m_pitchRotVel to `22.0f`, and sets the @ref eStatus::LargeFlipHit bit in @ref Status.
void KartAction::startLargeFlipAction() {
    constexpr EGG::Vector3f INIT_VEL = EGG::Vector3f(0.0f, 60.0f, 0.0f);
    constexpr f32 INIT_PITCH_VEL = 22.0f;

    dynamics()->setExtVel(INIT_VEL);
    dynamics()->setAngVel0(EGG::Vector3f::zero);

    if (m_currentAction == Action::HighLaunchLoseItem) {
        calcSideFromHitDepth();
        dynamics()->setExtVel(extVel() + m_launchDir * -20.0f);
    }

    Item::ItemDirector::Instance()->kartItem(0).clear();

    m_pitchTraveled = 0.0f;
    m_pitch = 0.0f;
    m_pitchRotVel = INIT_PITCH_VEL;
    m_wobblePhase = 0.0f;
    m_flipBounceFrames = 0;

    status().setBit(eStatus::LargeFlipHit);
}

/// @addr{0x80569774}
/// @brief Starts a long crush action
/// @details The crush animation lasts 90 frames (stored to @ref m_crushActionDuration) and the
/// kart remains crushed for 480 frames afterwards.
void KartAction::startLongPressAction() {
    constexpr u32 ACTION_DURATION = 90;
    constexpr u16 CRUSH_DURATION = 480;

    m_crushActionDuration = ACTION_DURATION;
    activateCrush(CRUSH_DURATION);
}

/// @addr{0x80569978}
/// @brief Starts a short crush action
/// @details The crush animation lasts 30 frames (stored to @ref m_crushActionDuration) and the kart
/// remains crushed for 240 frames afterwards.
void KartAction::startShortPressAction() {
    constexpr u32 ACTION_DURATION = 30;
    constexpr u16 CRUSH_DURATION = 240;

    m_crushActionDuration = ACTION_DURATION;
    activateCrush(CRUSH_DURATION);
}

/// @addr{0x80568000}
/// @brief Called when the kart begins to spin out from a fireball and rotates 720 degrees
/// @details Calls @ref startRotation() to initiate the spin rotation.
void KartAction::startFireSpin() {
    startRotation(2);
}

/// @addr{0x80568058}
/// @brief Called when the kart begins to spin out and shrink in size temporarily
/// @details Calls @ref startRotation() to initiate the spin rotation.
void KartAction::startSpinShrinkAction() {
    startRotation(1);
}

/* ================================ *
 *     CALC FUNCTIONS
 * ================================ */

/// @addr{0x80568204}
/// @brief Runs every frame while a spinout action is active
/// @return `true` if the spinout action has finished, `false` otherwise.
/// @details Calculates the current rotation of the kart based off the current yaw rotational
/// velocity from the action.
bool KartAction::calcSpin() {
    calcUp();
    bool finished = calcRotation();

    m_rotation.setAxisRotation(DEG2RAD * (m_rotAngle * m_rotationSide), m_up);
    physics()->composeExtraRot(m_rotation);
    return finished;
}

/// @addr{0x80568AA8}
/// @brief Runs every frame while a launch action is active
/// @return `true` if the launch action has finished, `false` otherwise.
/// @details Calculates the current rotation of the kart around @ref m_rotAxis from @ref m_rotAngle.
/// If the kart is landing, decays the rotation. Once the action has ended, decays the rotation as
/// well.
bool KartAction::calcLaunchAction() {
    constexpr u32 ACTION_DURATION = 100;

    if (m_flags.offBit(eFlags::Landing)) {
        calcRotation();
        calcLanding();
    }

    bool actionEnded = m_frame >= ACTION_DURATION;

    if (actionEnded) {
        if (m_flags.offBit(eFlags::Landing)) {
            physics()->composeDecayingExtraRot(m_rotation);
        }
    } else if (m_flags.offBit(eFlags::Landing)) {
        m_rotation.setAxisRotation(DEG2RAD * m_rotAngle, m_rotAxis);
        physics()->composeExtraRot(m_rotation);
    }

    return actionEnded;
}

/// @addr{0x80568D34}
/// @brief Runs every frame while a launch action with two flips away from the object is active
/// @return `true` if the flip action has finished, `false` otherwise.
/// @details Calculates the current rotation of the kart around @ref m_rotAxis from @ref m_rotAngle.
/// If the kart has bounced off the ground mid-action, then applies an instantaneous upwards
/// velocity. If the kart is landing after the bounce, decays the rotation. Once the action has
/// ended, decays the rotation as well.
bool KartAction::calcActionAwayFlipTwice() {
    constexpr u32 ACTION_DURATION = 140;

    auto &status = state()->status();
    if (status.onBit(eStatus::GroundStart)) {
        if (m_groundStartLaunchTimer++ == 0) {
            EGG::Vector3f nextExtVel = extVel();
            nextExtVel.y = 25.0f;
            dynamics()->setExtVel(nextExtVel);
        }
    }

    if (m_flags.offBit(eFlags::Landing)) {
        calcRotation();
        calcLanding();
    }

    bool actionEnded = m_frame >= ACTION_DURATION;

    if (actionEnded) {
        if (m_flags.offBit(eFlags::Landing)) {
            physics()->composeDecayingExtraRot(m_rotation);
        }
    } else if (m_flags.offBit(eFlags::Landing)) {
        m_rotation.setAxisRotation(DEG2RAD * m_rotAngle, m_rotAxis);
        physics()->composeExtraRot(m_rotation);
    }

    return actionEnded;
}

/// @addr{0x805692B4}
/// @brief Runs every frame while a large launch action is active
/// @return `true` if the large flip action has finished, `false` otherwise.
/// @details Calculates the current pitch of the kart based off of the current pitch rotational
/// velocity from the action. Also applies a wobble effect throughout the action. If the kart is not
/// touching the ground, sets the x and z external velocity of the vehicle to 0. If the kart has
/// bounced off the ground mid-action, then applies a small instantaneous upwards velocity. If the
/// kart is landing after the bounce, decays the rotation. Once the action has ended, decays the
/// rotation as well.
bool KartAction::calcLargeFlipAction() {
    constexpr f32 PITCH_DECAY = 0.971f;
    constexpr f32 TOTAL_DELTA_PITCH = 720.0f;
    constexpr f32 PHASE_DELTA = 4.0f;
    constexpr f32 WOBBLE_AMPLITUDE = 18.1f;
    constexpr f32 BOUNCE_FACTOR = 5.0f;

    bool decayingRot = false;
    bool stuntRot = false;

    if (m_flags.onBit(eFlags::FlipBounce)) {
        ++m_flipBounceFrames;
    } else {
        if (m_pitchTraveled < TOTAL_DELTA_PITCH) {
            m_pitchTraveled += m_pitchRotVel;
            m_pitch -= m_pitchRotVel;
            m_pitchRotVel *= (m_pitchRotVel > 1.0f) ? PITCH_DECAY : 1.0f;
        } else {
            m_pitch = 0.0f;
        }

        f32 sin;

        if (EGG::Mathf::abs(m_wobblePhase) < 360.0f) {
            m_wobblePhase += PHASE_DELTA;
            sin = EGG::Mathf::SinFIdx(DEG2FIDX * m_wobblePhase);
        } else {
            sin = 0.0f;
        }

        EGG::Matrix34f mat = EGG::Matrix34f::fromAxisRotation(DEG2RAD * (WOBBLE_AMPLITUDE * sin),
                EGG::Vector3f::ez);
        m_rotation.setAxisRotation(DEG2RAD * m_pitch, mat.ps_multVector(EGG::Vector3f::ex));

        stuntRot = true;
    }

    bool actionEnded = false;
    auto &status = KartObjectProxy::status();
    bool touchingGround = status.onBit(eStatus::TouchingGround);

    if (m_flags.offBit(eFlags::LandingFromFlip) && touchingGround && move()->up().y > 0.0f &&
            m_frame > 50) {
        m_flags.setBit(eFlags::LandingFromFlip);
        dynamics()->setExtVel(move()->up().proj(EGG::Vector3f::ey) * BOUNCE_FACTOR);
    }

    if ((m_currentAction != Action::HighLaunchLoseItem && m_frame < 10) || !touchingGround) {
        dynamics()->setExtVel(EGG::Vector3f(0.0f, extVel().y, 0.0f));
    }

    if ((touchingGround && move()->up().dot(EGG::Vector3f::ey) > 0.0f) || m_frame >= 300) {
        if (m_frame >= 40) {
            status.resetBit(eStatus::LargeFlipHit);
        }

        if (m_frame <= 120) {
            if (m_flags.onBit(eFlags::FlipBounce)) {
                if (m_flipBounceFrames > 30) {
                    actionEnded = true;
                }
            } else {
                if (m_frame >= 40 && m_frame <= 80) {
                    decayingRot = true;
                    m_flags.setBit(eFlags::FlipBounce);

                    // OPT: The game normally clears the LargeFlipHit status bit here, but we know
                    // it's already been cleared above if we enter this if-statement.
                }
            }
        } else {
            actionEnded = true;
        }
    }

    if (decayingRot) {
        physics()->composeDecayingStuntRot(m_rotation);
    } else if (stuntRot) {
        physics()->composeStuntRot(m_rotation);
    }

    return actionEnded;
}

/// @addr{0x80569A1C}
/// @brief Runs every frame while a crush action is active
/// @return `true` if the crush action has ended, `false` otherwise.
/// @details Caps the external velocity of the kart to be zero or downwards, and checks if @ref
/// m_crushActionDuration frames have elapsed in the crush action.
bool KartAction::calcPressAction() {
    EGG::Vector3f extVel = KartObjectProxy::extVel();
    extVel.y = std::min(0.0f, extVel.y);
    dynamics()->setExtVel(extVel);

    return m_frame > m_crushActionDuration;
}

/* ================================ *
 *     END FUNCTIONS
 * ================================ */

/// @addr{0x8056837C}
/// @brief Runs when a spinout action ends
/// @param newActionStarting `true` if this action ended because a higher priority action is
/// starting
/// @details If `newActionStarting` is `true`, then calls @ref
/// KartPhysics::composeDecayingExtraRot() to decay the rotation of the kart.
void KartAction::endSpin(bool newActionStarting) {
    if (newActionStarting) {
        physics()->composeDecayingExtraRot(m_rotation);
    }
}

/// @addr{0x80568C7C} @addr{0x805686DC} @addr{0x80568F68}
/// @brief Runs when a launch action ends
/// @param newActionStarting `true` if this action ended because a higher priority action is
/// starting
/// @details If `newActionStarting` is `true`, then calls @ref
/// KartPhysics::composeDecayingExtraRot() to decay the rotation of the kart.
void KartAction::endLaunchAction(bool newActionStarting) {
    if (newActionStarting) {
        physics()->composeDecayingExtraRot(m_rotation);
    }
}

} // namespace Kinoko::Kart
