#pragma once

#include "game/kart/KartMove.hh"
#include "game/kart/KartObject.hh"
#include "game/kart/KartObjectManager.hh"

namespace Kinoko::Render {

/// @brief Tracks the current state of a camera (either the front or backwards player camera)
class KartCameraState {
    /// @brief Grants @ref KartCamera direct access to the camera state
    friend class KartCamera;

public:
    /// @brief Constructor
    /// @details Zero-initializes all members.
    KartCameraState() {
        m_pos.setZero();
        m_bigAirHeight = 0.0f;
        m_downPitchRatio = 0.0f;
        m_prevPos.setZero();
        m_dist = 0.0f;
        m_bigAirFallPitch = 0.0f;
        m_targetPos.setZero();
    }

    /// @brief Default destructor
    ~KartCameraState() = default;

    /// @addr{0x805A1C3C}
    /// @brief Resets the camera's distance and big air pitch
    /// @details Sets @ref m_dist and @ref m_bigAirFallPitch to zero.
    void init() {
        m_dist = 0.0f;
        m_bigAirFallPitch = 0.0f;
    }

private:
    EGG::Vector3f m_pos;     ///< The current position of the camera
    f32 m_bigAirHeight;      ///< Additional camera height applied after 20 frames of airtime
    f32 m_downPitchRatio;    ///< Smoothed ratio that scales the camera's downward pitch
    EGG::Vector3f m_prevPos; ///< The camera's position after its last collision-free check
    f32 m_dist;              ///< Orbit distance from @ref m_targetPos
    f32 m_bigAirFallPitch;   ///< Pitch (in radians) applied when falling after 20 frames of airtime
    EGG::Vector3f m_targetPos; ///< The position the camera looks towards
};

/// @brief Manager class for the forward and backwards cameras
/// @details Responsible for setting the camera state and performing camera collision checks.
/// @note Kinoko only implements the camera because its collision checks (see
/// @ref CalcCollision()) can update the transformation matrix of a drivable object. On DS Delfino
/// Square, this can affect @ref Field::ObjectTownBridge, so skipping the camera could cause
/// desyncs.
class KartCamera {
    /// @brief Grants access to the singleton so a @ref Host::Context can restore the instance's
    /// state on context switch
    friend class Host::Context;

public:
    /// @addr{0x805A2034}
    /// @brief Initializes the camera's parameters and position
    /// @details Stores the first kart's camera parameters in @ref m_camParams, then calls
    /// @ref initPos().
    void init() {
        auto *param = Kart::KartObjectManager::Instance()->object(0)->param();
        m_camParams = &param->camera();

        initPos();
    }

    void calc();

    /// @beginSingletonFuncs

    static KartCamera *CreateInstance();
    static void DestroyInstance();

    /// @brief Returns the singleton instance of the @ref KartCamera
    /// @return A pointer to the singleton instance of the @ref KartCamera
    [[nodiscard]] static KartCamera *Instance() {
        return s_instance;
    }

    /// @endSingletonFuncs

private:
    EGG_NEW_DELETE_FRIEND

    KartCamera();
    ~KartCamera();

    /// @addr{0x805A2B84}
    /// @brief Interpolates the camera's forward direction towards the kart's smoothed forward
    /// vector
    /// @param t The interpolation rate
    /// @param proxy The kart that the camera follows
    /// @details Also recomputes @ref m_right from the new forward direction.
    void calcForward(f32 t, const Kart::KartObjectProxy *proxy) {
        m_forward = m_forward.interpolate(t, proxy->move()->smoothedForward());
        m_right = EGG::Vector3f::ey.perpInPlane(m_forward, true);
    }

    void calcDriftOffset(const Kart::KartObjectProxy *proxy);
    void calcCamera(f32 horizInterpRate, f32 vertInterpRate, f32 fastVertInterpRate,
            KartCameraState &state, bool isBackwards, const Kart::KartObjectProxy *proxy,
            const EGG::Vector3f &targetPos) const;
    void initPos();

    static void CalcAirtimeHeight(KartCameraState &state, const Kart::KartObjectProxy *proxy);
    static void CalcCollision(KartCameraState &state, bool isBackwards);

    f32 m_driftYaw;          ///< The camera's yaw offset (in degrees) induced by drifting
    f32 m_hopPosY;           ///< Smoothed hop height, subtracted from the camera's target height
    EGG::Vector3f m_forward; ///< The camera's forward direction
    EGG::Vector3f m_right;   ///< The camera's right direction

    /// @brief The kart's camera parameters
    /// @warning Kinoko assumes the use of the 16:9 camera. It is possible for a time trial
    /// desync to occur due to the difference in camera distance between 4:3 and 16:9. This
    /// varying distance can cause an ObjectKCL transformation matrix to be updated for one
    /// camera's collision check but not the other. As far as we know, this can only occur on
    /// the DS Delfino Square @ref Field::ObjectTownBridge, and there are no naturally occurring
    /// desyncs of this type.
    const Kart::KartCameraParam *m_camParams;

    KartCameraState m_forwardCamera;  ///< Forward camera state
    KartCameraState m_backwardCamera; ///< Rear camera state

    /// @brief The singleton instance of the @ref KartCamera
    /// @note In the base game, each player has their own @ref KartCamera. Since Kinoko only has
    /// one player, it is a singleton instead.
    static KartCamera *s_instance;
};

} // namespace Kinoko::Render
