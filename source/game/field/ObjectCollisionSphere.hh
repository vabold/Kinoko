#pragma once

#include "game/field/ObjectCollisionBase.hh"

namespace Kinoko::Field {

/// @brief Defines the collision for a spherical object
class ObjectCollisionSphere final : public ObjectCollisionBase {
public:
    ObjectCollisionSphere(f32 radius, const EGG::Vector3f &center);
    ~ObjectCollisionSphere() override;

    void transform(const EGG::Matrix34f &mat, const EGG::Vector3f &scale) override;
    void transform(const EGG::Matrix34f &mat, const EGG::Vector3f &scale,
            const EGG::Vector3f &speed) override;
    [[nodiscard]] const EGG::Vector3f &getSupport(const EGG::Vector3f &v) const override;
    [[nodiscard]] f32 getBoundingRadius() const override;

    /// @beginGetters

    /// @brief Gets the base radius of the sphere
    /// @return The base radius of the sphere, @ref m_radius
    [[nodiscard]] f32 radius() const {
        return m_radius;
    }

    /// @brief Gets the current scaled radius of the sphere
    /// @return The scaled radius of the sphere, @ref m_scaledRadius
    [[nodiscard]] f32 scaledRadius() const {
        return m_scaledRadius;
    }

    /// @brief Gets the center position of the sphere in world space
    /// @return The center position of the sphere in world space, @ref m_center
    [[nodiscard]] const EGG::Vector3f &center() const {
        return m_center;
    }

    /// @endGetters

private:
    bool m_hasTranslation;      ///< Whether the last transform included a velocity
    const f32 m_radius;         ///< The radius of the sphere
    const EGG::Vector3f m_pos;  ///< The position of the sphere in local space
    f32 m_scaledRadius;         ///< The scaled radius of the sphere
    EGG::Vector3f m_scaledPos;  ///< The scaled position of the sphere in local space
    EGG::Vector3f m_center;     ///< The position of the sphere in world space
    EGG::Vector3f m_prevCenter; ///< The sphere's world position offset back by the velocity
};

} // namespace Kinoko::Field
