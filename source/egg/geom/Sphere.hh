#pragma once

#include "egg/math/Vector.hh"

namespace Kinoko::EGG {

/// @brief A sphere in 3D space
struct Sphere3f {
    /// @brief Constructor
    /// @param v The sphere's center
    /// @param r The sphere's radius
    constexpr Sphere3f(const Vector3f &v, f32 r) : pos(v), radius(r) {}

    /// @addr{0x8051A07C}
    /// @brief Checks whether this sphere is completely inside another sphere
    /// @param rhs The other sphere
    /// @return Whether this sphere is completely inside `rhs`
    /// @details Not actually part of EGG. Included here for compartmentalization.
    [[nodiscard]] constexpr bool isInsideOtherSphere(const Sphere3f &rhs) const {
        f32 radiusDiff = rhs.radius - radius;
        if (radiusDiff < 0.0f) {
            return false;
        }

        return rhs.pos.ps_sqDistance(this->pos) < radiusDiff * radiusDiff;
    }

    Vector3f pos; ///< The sphere's center
    f32 radius;   ///< The sphere's radius
};

} // namespace Kinoko::EGG
