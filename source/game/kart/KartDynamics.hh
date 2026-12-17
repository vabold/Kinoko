#pragma once

#include <egg/math/Matrix.hh>

namespace Kinoko::Kart {

/// @brief State management for most components of a kart's physics
/// @details Whenever another kart class is done with their calculations, they call into this class
/// to set the relevant variables. For example, @ref KartMove::calcSpeed() calculates the
/// kart's acceleration and subsequently sets the internal velocity in this class.
class KartDynamics {
public:
    KartDynamics();
    virtual ~KartDynamics();

    void init();
    void resetInternalVelocity();
    void setInertia(const EGG::Vector3f &m, const EGG::Vector3f &n);
    void setBspParams(f32 rotSpeed, const EGG::Vector3f &m, const EGG::Vector3f &n,
            bool skipInertia);
    void calc(f32 maxSpeed, bool air);
    void reset();
    void applySuspensionWrench(const EGG::Vector3f &pos, const EGG::Vector3f &fLinear,
            const EGG::Vector3f &fRot, bool ignoreX);
    void applyWrenchScaled(const EGG::Vector3f &pos, const EGG::Vector3f &fLinear, f32 scale);
    void addForce(const EGG::Vector3f &force);
    [[nodiscard]] EGG::Matrix34f calcWorldInvInertiaTensor() const;

    /// @beginSetters

    /// @brief Sets the current position of the kart
    /// @param pos The new position of the kart
    void setPos(const EGG::Vector3f &pos) {
        m_pos = pos;
    }

    /// @brief Sets the gravity affecting the kart
    /// @param gravity The new gravity value
    void setGravity(f32 gravity) {
        m_gravity = gravity;
    }

    /// @brief Sets the main rotation quaternion of the kart
    /// @param q The new main rotation quaternion of the kart
    void setMainRot(const EGG::Quatf &q) {
        m_mainRot = q;
    }

    /// @brief Sets the full rotation quaternion of the kart
    /// @param q The new full rotation quaternion of the kart
    void setFullRot(const EGG::Quatf &q) {
        m_fullRot = q;
    }

    /// @brief Sets the stunt rotation quaternion of the kart
    /// @param q The new stunt rotation quaternion of the kart
    void setStuntRot(const EGG::Quatf &q) {
        m_stuntRot = q;
    }

    /// @brief Sets the extra rotation quaternion of the kart
    /// @param q The new extra rotation quaternion of the kart
    void setExtraRot(const EGG::Quatf &q) {
        m_extraRot = q;
    }

    /// @brief Sets the internal velocity of the kart
    /// @param v The new internal velocity of the kart
    void setIntVel(const EGG::Vector3f &v) {
        m_intVel = v;
    }

    /// @brief Sets the up direction of the kart
    /// @param v The new up direction of the kart
    void setUp(const EGG::Vector3f &v) {
        m_up = v;
    }

    /// @brief Sets the stabilization factor of the kart
    /// @param val The new stabilization factor of the kart
    void setStabilizationFactor(f32 val) {
        m_stabilizationFactor = val;
    }

    /// @brief Sets the total force acting on the kart
    /// @param v The new total force acting on the kart
    void setTotalForce(const EGG::Vector3f &v) {
        m_totalForce = v;
    }

    /// @brief Sets the external velocity of the kart
    /// @param v The new external velocity of the kart
    void setExtVel(const EGG::Vector3f &v) {
        m_extVel = v;
    }

    /// @brief Sets the torque-related angular velocity of the kart
    /// @param v The new torque-related angular velocity of the kart
    void setAngVel0(const EGG::Vector3f &v) {
        m_angVel0 = v;
    }

    /// @brief Sets the moving object velocity of the kart
    /// @param v The new moving object velocity of the kart
    void setMovingObjVel(const EGG::Vector3f &v) {
        m_movingObjVel = v;
    }

    /// @brief Sets the moving road velocity of the kart
    /// @param v The new moving road velocity of the kart
    void setMovingRoadVel(const EGG::Vector3f &v) {
        m_movingRoadVel = v;
    }

    /// @brief Sets the main angular velocity of the kart
    /// @param v The new main angular velocity of the kart
    void setAngVel2(const EGG::Vector3f &v) {
        m_angVel2 = v;
    }

    /// @brief Sets the dampener for torque-related angular velocity
    /// @param val The new dampener value for torque-related angular velocity
    void setAngVel0YFactor(f32 val) {
        m_angVel0YFactor = val;
    }

    /// @brief Sets the scale of the kart
    /// @param v The new scale of the kart
    void setScale(const EGG::Vector3f &v) {
        m_scale = v;
    }

    /// @brief Sets the target up vector of the kart
    /// @param v The new target up vector of the kart
    void setStabilizeUp(const EGG::Vector3f &v) {
        m_stabilizeUp = v;
    }

    /// @brief Sets whether the kart should be forced upright
    /// @param isSet Whether to force the kart upright
    void setForceUpright(bool isSet) {
        m_forceUpright = isSet;
    }

    /// @brief Sets whether the kart is affected by gravity
    /// @param isSet Whether to disable gravity for the kart
    void setNoGravity(bool isSet) {
        m_noGravity = isSet;
    }

    /// @brief Sets whether the Y component of the external velocity should be reset to zero
    /// @param isSet Whether to reset the Y component of the external velocity
    void setKillExtVelY(bool isSet) {
        m_killExtVelY = isSet;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Gets the inverse inertia tensor of the kart
    /// @return The inverse inertia tensor of the kart, @ref m_invInertiaTensor
    [[nodiscard]] const EGG::Matrix34f &invInertiaTensor() const {
        return m_invInertiaTensor;
    }

    /// @brief Gets the dampener applied to @ref m_angVel0
    /// @return The dampener applied for torque-related angular velocity, @ref m_angVel0Factor
    [[nodiscard]] f32 angVel0Factor() const {
        return m_angVel0Factor;
    }

    /// @brief Gets the position of the kart
    /// @return The position of the kart, @ref m_pos
    [[nodiscard]] const EGG::Vector3f &pos() const {
        return m_pos;
    }

    /// @brief Gets the current velocity of the kart (the sum of internal and external velocities)
    /// @return The current velocity of the kart, @ref m_velocity
    [[nodiscard]] const EGG::Vector3f &velocity() const {
        return m_velocity;
    }

    /// @brief Gets the current gravitational acceleration on the kart
    /// @return The current gravitational acceleration on the kart, @ref m_gravity
    [[nodiscard]] f32 gravity() const {
        return m_gravity;
    }

    /// @brief Gets the internal velocity of the kart
    /// @return The internal velocity of the kart, @ref m_intVel
    [[nodiscard]] const EGG::Vector3f &intVel() const {
        return m_intVel;
    }

    /// @brief Gets the main rotation quaternion of the kart
    /// @return The main rotation quaternion of the kart, @ref m_mainRot
    [[nodiscard]] const EGG::Quatf &mainRot() const {
        return m_mainRot;
    }

    /// @brief Gets the full/combined rotation quaternion of the kart
    /// @return The full rotation quaternion of the kart, @ref m_fullRot
    [[nodiscard]] const EGG::Quatf &fullRot() const {
        return m_fullRot;
    }

    /// @brief Gets the total force applied on the kart
    /// @return The total force applied on the kart, @ref m_totalForce
    [[nodiscard]] const EGG::Vector3f &totalForce() const {
        return m_totalForce;
    }

    /// @brief Gets the external velocity of the kart
    /// @return The external velocity of the kart, @ref m_extVel
    [[nodiscard]] const EGG::Vector3f &extVel() const {
        return m_extVel;
    }

    /// @brief Gets the angular velocity induced from @ref m_totalTorque
    /// @return The angular velocity induced from torque, @ref m_angVel0
    [[nodiscard]] const EGG::Vector3f &angVel0() const {
        return m_angVel0;
    }

    /// @brief Gets the velocity induced from moving objects
    /// @return The velocity induced from moving objects, @ref m_movingObjVel
    [[nodiscard]] const EGG::Vector3f &movingObjVel() const {
        return m_movingObjVel;
    }

    /// @brief Gets the velocity induced from moving water
    /// @return The velocity induced from moving water, @ref m_movingRoadVel
    [[nodiscard]] const EGG::Vector3f &movingRoadVel() const {
        return m_movingRoadVel;
    }

    /// @brief Gets the main component of angular velocity
    /// @return The main component of angular velocity, @ref m_angVel2
    [[nodiscard]] const EGG::Vector3f &angVel2() const {
        return m_angVel2;
    }

    /// @brief Gets the forward/backward component of @ref m_extVel
    /// @return The forward/backward component of external velocity, @ref m_headingExtVel
    [[nodiscard]] f32 headingExtVel() const {
        return m_headingExtVel;
    }

    /// @brief Gets the resistance to rotational change, as a 3x3 matrix
    /// @return The resistance to rotational change, as a 3x3 matrix, @ref m_inertiaTensor
    [[nodiscard]] const EGG::Matrix34f &inertiaTensor() const {
        return m_inertiaTensor;
    }

    /// @brief Gets the acceleration, which is basically @ref m_totalForce
    /// @return The acceleration, which is basically @ref m_totalForce, @ref m_acceleration
    [[nodiscard]] const EGG::Vector3f &acceleration() const {
        return m_acceleration;
    }

    /// @brief Gets the min of the max speed and the magnitude of @ref m_velocity
    /// @return The min of the max speed and the magnitude of @ref m_velocity, @ref m_speedNorm
    [[nodiscard]] f32 speedNorm() const {
        return m_speedNorm;
    }

    /// @brief Gets the torque from linear motion and rotation
    /// @return The torque from linear motion and rotation, @ref m_totalTorque
    [[nodiscard]] const EGG::Vector3f &totalTorque() const {
        return m_totalTorque;
    }

    /// @brief Gets the rotation from trick animations
    /// @return The rotation from trick animations, @ref m_stuntRot
    [[nodiscard]] const EGG::Quatf &stuntRot() const {
        return m_stuntRot;
    }

    /// @brief Gets the rotation from automatic drifts and actions
    /// @return The rotation from automatic drifts and actions, @ref m_extraRot
    [[nodiscard]] const EGG::Quatf &extraRot() const {
        return m_extraRot;
    }

    /// @brief Gets the unit vector pointing up from the vehicle
    /// @return The unit vector pointing up from the vehicle, @ref m_up
    [[nodiscard]] const EGG::Vector3f &up() const {
        return m_up;
    }

    /// @brief Gets the scalar for damping the main rotation
    /// @return The scalar for damping the main rotation, @ref m_stabilizationFactor
    [[nodiscard]] f32 stabilizationFactor() const {
        return m_stabilizationFactor;
    }

    /// @brief Gets the bike-only target up vector used for stabilization
    /// @return The bike-only target up vector used for stabilization, @ref m_stabilizeUp
    [[nodiscard]] const EGG::Vector3f &stabilizeUp() const {
        return m_stabilizeUp;
    }

    /// @brief Gets the scalar for damping angular velocity
    /// @return The scalar for damping angular velocity, @ref m_angVel0YFactor
    [[nodiscard]] f32 angVel0YFactor() const {
        return m_angVel0YFactor;
    }

    /// @brief Gets the kart's current per-axis scale
    /// @return The kart's current per-axis scale, @ref m_scale
    [[nodiscard]] const EGG::Vector3f &scale() const {
        return m_scale;
    }

    /// @brief Gets whether the vehicle is being returned to an upwards orientation
    /// @return Whether the vehicle is being returned to an upwards orientation, @ref m_forceUpright
    [[nodiscard]] bool isForceUpright() const {
        return m_forceUpright;
    }

    /// @brief Gets whether gravity is disabled while respawning
    /// @return Whether gravity is disabled while respawning, @ref m_noGravity
    [[nodiscard]] bool noGravity() const {
        return m_noGravity;
    }

    /// @brief Gets whether external velocity is capped at zero
    /// @return Whether external velocity is capped at zero, @ref m_killExtVelY
    [[nodiscard]] bool killExtVelY() const {
        return m_killExtVelY;
    }

    /// @endGetters

protected:
    EGG::Matrix34f m_inertiaTensor;    ///< Resistance to rotational change, as a 3x3 matrix
    EGG::Matrix34f m_invInertiaTensor; ///< The inverse of @ref m_inertiaTensor
    f32 m_angVel0Factor;               ///< Scalar for damping angular velocity
    EGG::Vector3f m_pos;               ///< The vehicle's position
    EGG::Vector3f m_extVel;            ///< Velocity induced by collisions
    EGG::Vector3f m_acceleration;      ///< Basically just @ref m_totalForce
    EGG::Vector3f m_angVel0;           ///< Angular velocity from @ref m_totalTorque
    EGG::Vector3f m_movingObjVel;      ///< Velocity from things like TF conveyors
    EGG::Vector3f m_angVel1;           ///< @unused
    EGG::Vector3f m_movingRoadVel;     ///< Velocity from Koopa Cape water
    EGG::Vector3f m_velocity;          ///< Sum of the linear velocities
    f32 m_speedNorm;                   ///< Min of the max speed and @ref m_velocity magnitude
    EGG::Vector3f m_angVel2;           ///< The main component of angular velocity
    EGG::Quatf m_mainRot;              ///< Rotation based on the angular velocities
    EGG::Quatf m_fullRot;              ///< The combination of the other rotations
    EGG::Vector3f m_totalForce;        ///< Basically just gravity
    EGG::Vector3f m_totalTorque;       ///< Torque from linear motion and rotation
    EGG::Quatf m_stuntRot;             ///< Rotation from trick animations. Copied from KartPhysics
    EGG::Quatf m_extraRot;             ///< Rotation from automatic drifts and actions
    f32 m_gravity;                     ///< Usually `-1.3f`, affected by @ref KartMove::calcDive()
    EGG::Vector3f m_intVel;            ///< What you typically consider to be the vehicle's speed
    EGG::Vector3f m_up;                ///< The unit vector pointing up from the vehicle
    f32 m_stabilizationFactor;         ///< Scalar for damping the main rotation
    f32 m_headingExtVel;               ///< The forward/backward component of @ref m_extVel
    EGG::Vector3f m_stabilizeUp;       ///< Bike-only target up vector used for stabilization
    f32 m_angVel0YFactor;              ///< Scalar for damping angular velocity
    EGG::Vector3f m_scale;             ///< The kart's current per-axis scale
    bool m_forceUpright;               ///< Returns the vehicle to upwards orientation
    bool m_noGravity;                  ///< Disables gravity while respawning
    bool m_killExtVelY;                ///< Caps external velocity at zero

private:
    virtual void forceUpright();
    virtual void stabilize();
};

/// @brief State management for most components of a bike's physics
/// @details Sharing the same members as KartDynamics, this class overrides some functions to
/// specifically handle bike physics.
class KartDynamicsBike final : public KartDynamics {
public:
    KartDynamicsBike();
    ~KartDynamicsBike() override;

private:
    void forceUpright() override;
    void stabilize() override;
};

} // namespace Kinoko::Kart
