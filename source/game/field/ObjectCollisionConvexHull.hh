#pragma once

#include "game/field/ObjectCollisionBase.hh"

namespace Kinoko::Field {

/// @brief Defines the collision for a convex hull
/// @details A convex hull is the smallest convex shape that encloses a given set of points.
class ObjectCollisionConvexHull : public ObjectCollisionBase {
public:
    ObjectCollisionConvexHull(const std::span<const EGG::Vector3f> &points);
    ~ObjectCollisionConvexHull() override;

    void transform(const EGG::Matrix34f &mat, const EGG::Vector3f &scale) override;
    void transform(const EGG::Matrix34f &mat, const EGG::Vector3f &scale,
            const EGG::Vector3f &speed) override;
    [[nodiscard]] const EGG::Vector3f &getSupport(const EGG::Vector3f &v) const override;
    [[nodiscard]] f32 getBoundingRadius() const override;

    /// @beginGetters

    /// @brief Gets the hull's vertices transformed into world space
    /// @return A view of the hull's world-space vertices, @ref m_worldPoints
    [[nodiscard]] std::span<const EGG::Vector3f> worldPoints() const {
        return m_worldPoints.view();
    }

    /// @brief Gets the scaled radius of the hull's bounding sphere
    /// @return The scaled radius of the hull's bounding sphere, @ref m_scaledRadius
    [[nodiscard]] f32 scaledRadius() const {
        return m_scaledRadius;
    }

    /// @endGetters

    /// @beginSetters

    /// @addr{0x8080C414}
    /// @brief Sets the scaled radius of the bounding sphere
    /// @param val The new scaled radius value
    void setBoundingRadius(f32 val) {
        m_scaledRadius = val;
    }

    /// @endSetters

    /// @addr{0x8081E254}
    /// @brief Gets the initial radius of the bounding sphere
    /// @return The initial radius of the bounding sphere, @ref INIT_RADIUS
    /// @details This is normally a non-static member function, but the initial radius is always set
    /// to @ref INIT_RADIUS in both constructors and never changes.
    [[nodiscard]] static f32 InitRadius() {
        return INIT_RADIUS;
    }

protected:
    ObjectCollisionConvexHull(size_t count);

    owning_span<EGG::Vector3f> m_points; ///< Array of hull vertices in local space

private:
    owning_span<EGG::Vector3f> m_worldPoints; ///< Array of hull vertices in world space
    f32 m_scaledRadius;                       ///< Scaled radius of the bounding sphere

    /// @brief The initial radius of the bounding sphere for all convex hull objects
    static constexpr f32 INIT_RADIUS = 70.0f;
};

} // namespace Kinoko::Field
