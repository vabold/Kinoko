#include "KartCamera.hh"

#include "game/field/CollisionDirector.hh"
#include "game/field/ObjectDrivableDirector.hh"

namespace Kinoko::Render {

/// @addr{0x805A21D0}
/// @brief Every frame, updates the front and rear cameras to follow the kart
/// @details Smooths the kart's hop height and subtracts it from the target position, so that
/// hops don't move the camera. Then updates the forward direction via @ref calcForward(), the
/// drift yaw via @ref calcDriftOffset(), and both cameras via @ref calcCamera(). Lastly, checks
/// both cameras for collision via @ref calcCollision().
/// @note Kinoko skips the camera entirely when there are no drivable objects requiring per-frame
/// calculations. Nothing reads the camera's state, so its only effect on the simulation is the
/// transform update that its collision checks can trigger on moving @ref Field::ObjectKCL objects.
/// Static drivable objects resolve to the same transform and scale regardless of when they are
/// updated, and all other state touched by the camera's collision checks is reset before it is
/// next read.
void KartCamera::calc() {
    constexpr f32 HOP_POS_INTERP_RATE = 0.8f;
    constexpr f32 FORWARD_INTERP_RATE = 0.35f;
    constexpr f32 HORIZ_POS_INTERP_RATE = 0.05f;
    constexpr f32 VERT_POS_INTERP_RATE = 0.03f;
    constexpr f32 FAST_VERT_POS_INTERP_RATE = 0.1f;

    if (!Field::ObjectDrivableDirector::Instance()->hasCalcObjects()) {
        return;
    }

    const auto *kartObj = Kart::KartObjectManager::Instance()->object(0);
    EGG::Vector3f targetPos = kartObj->pos();
    m_hopPosY += HOP_POS_INTERP_RATE * (kartObj->move()->hopPosY() - m_hopPosY);
    targetPos.y -= m_hopPosY;

    calcForward(FORWARD_INTERP_RATE, kartObj);
    calcDriftOffset(kartObj);

    calcCamera(HORIZ_POS_INTERP_RATE, VERT_POS_INTERP_RATE, FAST_VERT_POS_INTERP_RATE,
            m_forwardCamera, false, kartObj, targetPos);
    calcCamera(HORIZ_POS_INTERP_RATE, VERT_POS_INTERP_RATE, FAST_VERT_POS_INTERP_RATE,
            m_backwardCamera, true, kartObj, targetPos);

    calcCollision(m_forwardCamera, false);
    calcCollision(m_backwardCamera, true);
}

/// @brief Creates the singleton instance of the @ref KartCamera
/// @return A pointer to the newly created @ref KartCamera instance
/// @pre The singleton instance of the @ref KartCamera must not already exist
KartCamera *KartCamera::CreateInstance() {
    ASSERT(!s_instance);
    s_instance = EGG::egg_new<KartCamera>();
    return s_instance;
}

/// @brief Destroys the singleton instance of the @ref KartCamera
/// @pre The singleton instance of the @ref KartCamera must already exist
void KartCamera::DestroyInstance() {
    ASSERT(s_instance);
    auto *instance = s_instance;
    s_instance = nullptr;
    EGG::egg_delete(instance);
}

/// @addr{0x805A1D10}
/// @brief Private constructor
/// @details Sets @ref m_hopPosY and @ref m_forward to zero and @ref m_camParams to `nullptr`.
KartCamera::KartCamera() : m_hopPosY(0), m_forward(EGG::Vector3f::zero), m_camParams(nullptr) {}

/// @addr{0x805A8F7C}
/// @brief Private default destructor
KartCamera::~KartCamera() = default;

/// @addr{0x805A3070}
/// @brief Updates the camera's yaw offset from drifting
/// @param proxy The kart that the camera follows
/// @details While the kart is manually drifting or hopping, moves @ref m_driftYaw by 0.5 degrees
/// per frame in the hop direction (reversed for inside-drifting bikes). The yaw is clamped to 15
/// degrees, plus 10% of the camera's downward pitch. Otherwise, moves @ref m_driftYaw back towards
/// zero by 0.5 degrees per frame with automatic drift or 1 degree per frame with manual drift.
void KartCamera::calcDriftOffset(const Kart::KartObjectProxy *proxy) {
    constexpr f32 MAX_DRIFT_YAW = 15.0f;
    constexpr f32 DOWNWARD_PITCH_SCALAR = 0.1f;
    constexpr f32 YAW_STEP_AUTOMATIC = 0.5f;
    constexpr f32 YAW_STEP_MANUAL = 1.0f;

    const auto &status = proxy->status();
    if (status.onBit(Kart::eStatus::DriftManual, Kart::eStatus::Hop)) {
        f32 yaw = static_cast<f32>(proxy->hopStickX()) * -0.5f;
        if (proxy->vehicleType() == Kart::KartParam::Stats::DriftType::Inside_Drift_Bike) {
            yaw *= -1.0f;
        }
        m_driftYaw += yaw;

        // OPT: The base game uses a max yaw of 10 degrees if eStatus::AutoDrift is on, but it is
        // always off here, since only manual drift can set eStatus::DriftManual or eStatus::Hop.
        f32 yawMax = MAX_DRIFT_YAW;
        f32 pitch = 90.0f - RAD2DEG * EGG::Mathf::acos(m_forward.dot(EGG::Vector3f::ey));
        if (pitch < 0.0f) {
            yawMax += DOWNWARD_PITCH_SCALAR * EGG::Mathf::abs(pitch);
        }

        m_driftYaw = std::clamp(m_driftYaw, -yawMax, yawMax);
    } else if (m_driftYaw != 0.0f) {
        f32 yawStep = status.onBit(Kart::eStatus::AutoDrift) ? YAW_STEP_AUTOMATIC : YAW_STEP_MANUAL;
        if (m_driftYaw > 0.0f) {
            m_driftYaw = std::max(0.0f, m_driftYaw - yawStep);
        } else {
            m_driftYaw = std::min(0.0f, m_driftYaw + yawStep);
        }
    }
}

/// @addr{0x805A34B0}
/// @brief Updates a camera's position to orbit the kart
/// @param horizInterpRate The rate at which the camera moves horizontally towards its target
/// @param vertInterpRate The rate at which the camera moves vertically towards its target
/// @param fastVertInterpRate The vertical rate used instead when the camera should catch up
/// quickly
/// @param state The camera state to update
/// @param isBackwards Whether the camera is the rear camera
/// @param proxy The kart that the camera follows
/// @param targetPos The position the camera looks towards
/// @details Computes the camera's orbit direction from its forward direction, the drift yaw, and
/// the big air pitch. When that direction's pitch is positive, an additional pitch scaled by
/// @ref KartCameraState::m_downPitchRatio is applied. The camera then moves towards its target
/// position behind the kart. While the kart is on the ground with a speed above 30 and the camera's
/// pitch is above 15 degrees, `fastVertInterpRate` is used for the vertical movement. Finally, the
/// camera is moved to exactly @ref KartCameraState::m_dist away from `targetPos`.
void KartCamera::calcCamera(f32 horizInterpRate, f32 vertInterpRate, f32 fastVertInterpRate,
        KartCameraState &state, bool isBackwards, const Kart::KartObjectProxy *proxy,
        const EGG::Vector3f &targetPos) const {
    constexpr f32 BIG_AIR_PITCH_CAP = 89.0f * DEG2RAD;

    EGG::Vector3f forwardDir = isBackwards ? -m_forward : m_forward;
    EGG::Vector3f pitchAxis = m_right.cross(forwardDir);
    pitchAxis.normalise();

    f32 driftYaw = DEG2RAD * m_driftYaw;

    // OPT: Normally the game flips the sign of driftYaw here when using automatic transmission, but
    // in that case, m_driftYaw is always zero.

    f32 bigAirPitch = std::min(BIG_AIR_PITCH_CAP, state.m_bigAirFallPitch);
    EGG::Matrix34f yawRotMat = EGG::Matrix34f::fromAxisRotation(driftYaw, m_right);
    EGG::Matrix34f bigAirPitchMat = EGG::Matrix34f::fromAxisRotation(bigAirPitch, pitchAxis);
    EGG::Vector3f orbitDir = yawRotMat.ps_multVector(bigAirPitchMat.ps_multVector(forwardDir));

    f32 pitch = 90.0f -
            RAD2DEG * EGG::Mathf::acos(std::clamp(orbitDir.dot(EGG::Vector3f::ey), -1.0f, 1.0f));
    const auto &status = proxy->status();

    // If camera is looking downwards
    if (pitch > 0.0f) {
        f32 fVar16 = status.onBit(Kart::eStatus::TouchingGround) ? 0.1f : 0.6f;
        state.m_downPitchRatio = state.m_downPitchRatio + 0.2f * (fVar16 - state.m_downPitchRatio);
        EGG::Matrix34f downPitchMat = EGG::Matrix34f::fromAxisRotation(
                DEG2RAD * pitch * state.m_downPitchRatio, pitchAxis);
        orbitDir = downPitchMat.ps_multVector(orbitDir);
    }
    orbitDir *= -1.0f;
    calcAirtimeHeight(state, proxy);
    state.m_pos += targetPos - state.m_targetPos;
    EGG::Vector3f posOffset = state.m_dist * orbitDir;
    posOffset.y += m_camParams->posY - proxy->cameraDistY() + state.m_bigAirHeight;

    EGG::Vector3f horizDelta = targetPos + posOffset - state.m_pos;
    f32 vertDelta = horizDelta.y;
    horizDelta.y = 0.0f;
    state.m_pos += horizInterpRate * horizDelta;

    if (status.onBit(Kart::eStatus::TouchingGround) && proxy->speed() > 30.0f && pitch > 15.0f) {
        vertInterpRate = fastVertInterpRate;
    }
    state.m_pos.y += vertDelta * vertInterpRate;

    EGG::Vector3f targetDelta = state.m_pos - targetPos;
    if (targetDelta.ps_length() != 0.0f) {
        state.m_pos = targetPos + state.m_dist * targetDelta.ps_normalize();
    }

    state.m_targetPos = targetPos;
}

/// @addr{0x805A463C}
/// @brief Updates the camera's height and pitch for big air
/// @param state The camera state to update
/// @param proxy The kart that the camera follows
/// @details After 20 frames of airtime, the camera rises 10 units per frame, up to 300 units. While
/// falling, the camera's pitch also moves towards a target that grows with the kart's downward
/// speed, up to 0.3 radians (about 17 degrees). Otherwise, the height resets to zero and the pitch
/// moves back towards zero.
void KartCamera::calcAirtimeHeight(KartCameraState &state,
        const Kart::KartObjectProxy *proxy) const {
    constexpr f32 BIG_AIR_HEIGHT_CAP = 300.0f;

    f32 targetPitch = 0.0f;
    f32 interpRate = 0.2f;
    const auto &status = proxy->status();

    if (status.onBit(Kart::eStatus::AirtimeOver20)) {
        state.m_bigAirHeight = std::min(BIG_AIR_HEIGHT_CAP, state.m_bigAirHeight + 10.0f);

        const EGG::Vector3f &vel = proxy->velocity();
        if (vel.y < 0.0f) {
            targetPitch = std::min(0.3f, 0.005f * -vel.y);
        }
        interpRate = 0.03f;
    } else {
        state.m_bigAirHeight = 0.0f;
    }

    state.m_bigAirFallPitch += interpRate * (targetPitch - state.m_bigAirFallPitch);
}

/// @addr{0x805A49BC}
/// @brief Initializes the camera's position and orientation
/// @details Resets the drift yaw and both camera states, and sets both cameras' distance from the
/// camera parameters. Then snaps the forward camera's direction and the position to the kart.
void KartCamera::initPos() {
    constexpr f32 FORWARD_INTERP_RATE = 1.0f;
    constexpr f32 HORIZ_POS_INTERP_RATE = 1.0f;
    constexpr f32 VERT_POS_INTERP_RATE = 1.0f;
    constexpr f32 FAST_VERT_POS_INTERP_RATE = 1.0f;

    m_driftYaw = 0.0f;
    m_forwardCamera.init();
    m_backwardCamera.init();
    m_backwardCamera.m_dist = m_camParams->dist;
    m_forwardCamera.m_dist = m_camParams->dist;

    const auto *kartObj = Kart::KartObjectManager::Instance()->object(0);
    calcForward(FORWARD_INTERP_RATE, kartObj);
    calcCamera(HORIZ_POS_INTERP_RATE, VERT_POS_INTERP_RATE, FAST_VERT_POS_INTERP_RATE,
            m_forwardCamera, false, kartObj, kartObj->pos());
}

/// @addr{0x805A5D70}
/// @brief Checks a camera for collision with drivable objects
/// @param state The camera state to check
/// @param isBackwards Whether the camera is the rear camera
/// @details If there is no collision, updates @ref KartCameraState::m_prevPos to the camera's
/// current position.
/// @note OPT: The base game checks the course KCL before the drivable objects. Kinoko skips it,
/// because it has no lasting side effects, and its result only feeds into
/// @ref KartCameraState::m_prevPos, which doesn't affect which drivable objects are reached or
/// updated.
void KartCamera::calcCollision(KartCameraState &state, bool isBackwards) const {
    constexpr f32 FRONT_RADIUS = 80.0f;
    constexpr f32 BACK_RADIUS = 140.0f;

    f32 radius = isBackwards ? BACK_RADIUS : FRONT_RADIUS;
    Field::CollisionInfo info;
    Field::KCLTypeMask mask;

    // OPT: Skip course KCL and only query drivable objects
    info.reset();
    Field::CollisionDirector::Instance()->resetCollisionEntries(&mask);

    if (!Field::ObjectDrivableDirector::Instance()->checkSphereFullPush(radius, state.m_pos,
                state.m_prevPos, Field::KCLMask::CAMERA_COLLIDABLE, &info, &mask, 0)) {
        state.m_prevPos = state.m_pos;
    }
}

KartCamera *KartCamera::s_instance = nullptr;

} // namespace Kinoko::Render
