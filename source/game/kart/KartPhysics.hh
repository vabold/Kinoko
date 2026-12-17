#pragma once

#include <egg/math/Matrix.hh>

namespace Kinoko::Kart {

class CollisionGroup;
class KartDynamics;
class KartParam;

/// @brief The physics "controller" layer that sits between higher-level kart logic and the
/// lower-level @ref KartDynamics subsystem
/// @details Owns the @ref KartDynamics subsystem and the kart's @ref CollisionGroup. Builds and
/// exposes the kart's pose matrix components. Handles rotation resulting from tricks and landings.
/// Also tracks moving object and moving road velocity.
class KartPhysics {
public:
    void reset();
    void updatePose();
    void calc(f32 maxSpeed, const EGG::Vector3f &scale, bool air);

    void composeMovingObjVel(const EGG::Vector3f &vel, f32 t);
    void composeDecayingMovingObjVel(f32 floorScalar, f32 airScalar, bool floor);
    void composeMovingRoadVel(const EGG::Vector3f &vel, f32 t);
    void shiftDecayMovingRoadVel(const EGG::Vector3f &v, f32 maxPullSpeed);
    void decayMovingRoadVel(f32 floorScalar, f32 airScalar, bool floor);

    /// @beginSetters

    /// @brief Sets the position of the kart on the last frame
    /// @param pos The position to set for the kart on the last frame
    void setPos(const EGG::Vector3f &pos) {
        m_pos = pos;
    }

    /// @brief Sets the velocity of the kart on the last frame
    /// @param vel The velocity to set for the kart on the last frame
    void setVelocity(const EGG::Vector3f &vel) {
        m_velocity = vel;
    }

    /// @addr{0x8059FC48}
    /// @brief Sets a rotation resulting from a trick that is applied for only the current frame
    /// @param rot The rotation to apply
    /// @details The provided `rot` is composed into @ref m_instantaneousStuntRot.
    void composeStuntRot(const EGG::Quatf &rot) {
        m_instantaneousStuntRot *= rot;
    }

    /// @addr{0x8059FD0C}
    /// @brief Sets a corrective rotation that is applied for only the current frame, such as when
    /// in a spinout action, in a launch action, or leaning in an automatic drift
    /// @param rot The rotation to apply
    /// @details The provided `rot` is composed into @ref m_instantaneousExtraRot.
    void composeExtraRot(const EGG::Quatf &rot) {
        m_instantaneousExtraRot *= rot;
    }

    /// @addr{0x8059FDD0}
    /// @brief Sets a rotation resulting from a trick that decays 10% per frame, such as when
    /// landing from a zipper trick
    /// @param rot The rotation to apply
    /// @details The provided `rot` is composed into @ref m_decayingStuntRot.
    void composeDecayingStuntRot(const EGG::Quatf &rot) {
        m_decayingStuntRot *= rot;
    }

    /// @addr{0x8059FE94}
    /// @brief Sets a corrective rotation that decays 10% per frame, such as when landing from a
    /// launch action
    /// @param rot The rotation to apply
    /// @details The provided `rot` is composed into @ref m_decayingExtraRot.
    void composeDecayingExtraRot(const EGG::Quatf &rot) {
        m_decayingExtraRot *= rot;
    }

    /// @addr{0x805A0410}
    /// @brief Clears the decaying stunt and extra rotations
    /// @details Sets @ref m_decayingStuntRot and @ref m_decayingExtraRot to the identity
    /// quaternion.
    void clearDecayingRot() {
        m_decayingStuntRot = EGG::Quatf::ident;
        m_decayingExtraRot = EGG::Quatf::ident;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Gets the underlying @ref KartDynamics subsystem
    /// @return A pointer to the underlying @ref KartDynamics subsystem, @ref m_dynamics
    [[nodiscard]] KartDynamics *dynamics() {
        return m_dynamics;
    }

    /// @brief Gets the underlying @ref KartDynamics subsystem
    /// @return A const pointer to the underlying @ref KartDynamics subsystem, @ref m_dynamics
    [[nodiscard]] const KartDynamics *dynamics() const {
        return m_dynamics;
    }

    /// @brief Gets the pose matrix of the kart
    /// @return A const reference to the pose matrix of the kart, @ref m_pose
    [[nodiscard]] const EGG::Matrix34f &pose() const {
        return m_pose;
    }

    /// @brief Gets the collision group of the kart
    /// @return A pointer to the collision group of the kart, @ref m_hitboxGroup
    [[nodiscard]] CollisionGroup *hitboxGroup() {
        return m_hitboxGroup;
    }

    /// @brief Gets the collision group of the kart
    /// @return A const pointer to the collision group of the kart, @ref m_hitboxGroup
    [[nodiscard]] const CollisionGroup *hitboxGroup() const {
        return m_hitboxGroup;
    }

    /// @brief Gets the x-axis pose of the kart
    /// @return A const reference to the x-axis of the kart, @ref m_xAxis
    [[nodiscard]] const EGG::Vector3f &xAxis() const {
        return m_xAxis;
    }

    /// @brief Gets the y-axis pose of the kart
    /// @return A const reference to the y-axis of the kart, @ref m_yAxis
    [[nodiscard]] const EGG::Vector3f &yAxis() const {
        return m_yAxis;
    }

    /// @brief Gets the z-axis pose of the kart
    /// @return A const reference to the z-axis of the kart, @ref m_zAxis
    [[nodiscard]] const EGG::Vector3f &zAxis() const {
        return m_zAxis;
    }

    /// @brief Gets the last frame's finalized position of the kart
    /// @return A const reference to the kart's finalized position on the last frame, @ref m_pos
    [[nodiscard]] const EGG::Vector3f &pos() const {
        return m_pos;
    }

    /// @brief Gets half of the kart's largest Z-axis hitbox extent
    /// @return The half length of the kart's largest Z-axis hitbox extent, @ref m_halfLength
    [[nodiscard]] f32 halfLength() const {
        return m_halfLength;
    }

    /// @brief Gets the last frame's finalized velocity of the kart
    /// @return The last frame's finalized velocity of the kart, @ref m_velocity
    [[nodiscard]] const EGG::Vector3f &velocity() const {
        return m_velocity;
    }

    /// @brief Gets the velocity of moving objects that the kart is driving on
    /// @return The velocity of moving objects that the kart is driving on, @ref m_movingObjVel
    [[nodiscard]] const EGG::Vector3f &movingObjVel() const {
        return m_movingObjVel;
    }

    /// @brief Gets the velocity of moving roads that the kart is driving on
    /// @return The velocity of moving roads that the kart is driving on, @ref m_movingRoadVel
    [[nodiscard]] const EGG::Vector3f &movingRoadVel() const {
        return m_movingRoadVel;
    }

    /// @brief Gets the trick rotation that decays 10% per frame
    /// @return The trick rotation that decays 10% per frame, @ref m_decayingStuntRot
    [[nodiscard]] const EGG::Quatf &decayingStuntRot() const {
        return m_decayingStuntRot;
    }

    /// @brief Gets the trick rotation applied only for the current frame
    /// @return The trick rotation applied only for the current frame, @ref m_instantaneousStuntRot
    [[nodiscard]] const EGG::Quatf &instantaneousStuntRot() const {
        return m_instantaneousStuntRot;
    }

    /// @brief Gets the combined stunt rotations
    /// @return The combined stunt rotations, @ref m_stuntRot
    [[nodiscard]] const EGG::Quatf &stuntRot() const {
        return m_stuntRot;
    }

    /// @brief Gets the corrective rotation that decays 10% per frame
    /// @return The corrective rotation that decays 10% per frame, @ref m_decayingExtraRot
    [[nodiscard]] const EGG::Quatf &decayingExtraRot() const {
        return m_decayingExtraRot;
    }

    /// @brief Gets the corrective rotation applied only for the current frame
    /// @return The corrective rotation applied only for the current frame, @ref
    /// m_instantaneousExtraRot
    [[nodiscard]] const EGG::Quatf &instantaneousExtraRot() const {
        return m_instantaneousExtraRot;
    }

    /// @brief Gets the combined corrective rotations
    /// @return The combined corrective rotations, @ref m_extraRot
    [[nodiscard]] const EGG::Quatf &extraRot() const {
        return m_extraRot;
    }

    /// @endGetters

    [[nodiscard]] static KartPhysics *Create(const KartParam &param);

private:
    EGG_NEW_DELETE_FRIEND

    KartPhysics(bool isBike);
    ~KartPhysics();

    KartDynamics *const m_dynamics;      ///< Pointer to the @ref KartDynamics subsystem
    CollisionGroup *const m_hitboxGroup; ///< Pointer to the @ref CollisionGroup subsystem
    EGG::Vector3f m_pos;                 ///< The last frame's finalized position of the kart
    EGG::Quatf m_decayingStuntRot;       ///< Trick rotation that decays 10% per frame
    EGG::Quatf m_instantaneousStuntRot;  ///< Trick rotation applied only for the current frame
    EGG::Quatf m_stuntRot;               ///< Combined stunt rotations
    EGG::Quatf m_decayingExtraRot;       ///< Corrective rotation that decays 10% per frame
    EGG::Quatf m_instantaneousExtraRot;  ///< Corrective rotation applied only for this frame
    EGG::Quatf m_extraRot;               ///< Combined corrective rotations
    EGG::Vector3f m_movingObjVel;        ///< Velocity of moving objects that the kart is driving on
    EGG::Vector3f m_movingRoadVel;       ///< Velocity of moving roads that the kart is driving on
    EGG::Matrix34f m_pose;               ///< The kart's current rotation and position
    EGG::Vector3f m_xAxis;               ///< The first column of the pose
    EGG::Vector3f m_yAxis;               ///< The second column of the pose
    EGG::Vector3f m_zAxis;               ///< The third column of the pose
    EGG::Vector3f m_velocity;            ///< The last frame's finalized velocity of the kart
    f32 m_halfLength;                    ///< Half of the kart's largest Z-axis hitbox extent
};

} // namespace Kinoko::Kart
