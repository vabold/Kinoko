#pragma once

#include "game/field/ObjectCollisionBase.hh"

namespace Kinoko::Field {

/// @brief Defines the collision for a cylindrical object
/// @details The cylinder is defined by a radius and height, and is centered at a given position.
/// The class caches the top and bottom points of the cylinder for efficient support point
/// calculations.
class ObjectCollisionCylinder final : public ObjectCollisionBase {
public:
    ObjectCollisionCylinder(f32 radius, f32 height, const EGG::Vector3f &center);
    ~ObjectCollisionCylinder() override;

    void transform(const EGG::Matrix34f &mat, const EGG::Vector3f &scale) override;
    void transform(const EGG::Matrix34f &mat, const EGG::Vector3f &scale,
            const EGG::Vector3f &speed) override;
    [[nodiscard]] const EGG::Vector3f &getSupport(const EGG::Vector3f &v) const override;
    [[nodiscard]] f32 getBoundingRadius() const override;

    /// @beginGetters

    /// @brief Gets the base radius of the cylinder
    /// @return The base radius of the cylinder, @ref m_radius
    [[nodiscard]] f32 radius() const {
        return m_radius;
    }

    /// @brief Gets the base half-height of the cylinder
    /// @return The base half-height of the cylinder, @ref m_height
    [[nodiscard]] f32 height() const {
        return m_height;
    }

    /// @brief Gets the current scaled radius of the cylinder
    /// @return The scaled radius of the cylinder, @ref m_scaledRadius
    [[nodiscard]] f32 scaledRadius() const {
        return m_scaledRadius;
    }

    /// @brief Gets the current scaled half-height of the cylinder
    /// @return The current scaled half-height of the cylinder, @ref m_scaledHeight
    [[nodiscard]] f32 scaledHeight() const {
        return m_scaledHeight;
    }

    /// @brief Gets the center position of the cylinder in world space
    /// @return The center position of the cylinder in world space, @ref m_center
    [[nodiscard]] const EGG::Vector3f &center() const {
        return m_center;
    }

    /// @brief Gets the top point of the cylinder in world space
    /// @return The top point of the cylinder in world space, @ref m_top
    [[nodiscard]] const EGG::Vector3f &top() const {
        return m_top;
    }

    /// @brief Gets the bottom point of the cylinder in world space
    /// @return The bottom point of the cylinder in world space, @ref m_bottom
    [[nodiscard]] const EGG::Vector3f &bottom() const {
        return m_bottom;
    }

    /// @endGetters

private:
    const f32 m_radius;        ///< The radius of the cylinder
    const f32 m_height;        ///< The half-height of the cylinder
    const EGG::Vector3f m_pos; ///< The center position of the cylinder in local space

    f32 m_scaledRadius;        ///< The scaled radius of the cylinder
    f32 m_scaledHeight;        ///< The scaled half-height of the cylinder
    EGG::Vector3f m_scaledPos; ///< The scaled center position of the cylinder in local space

    EGG::Vector3f m_center; ///< The center position of the cylinder in world space
    EGG::Vector3f m_top;    ///< The top point of the cylinder in world space
    EGG::Vector3f m_bottom; ///< The bottom point of the cylinder in world space
};

} // namespace Kinoko::Field
