#pragma once

#include "egg/math/Vector.hh"

namespace Kinoko::EGG {

/// @brief A plane in 3D space, expressed as `n.dot(x) + d = 0` for each point `x` on the plane
/// @details Documentation from Real-Time Collision Detection by Christer Ericson,
/// published by Morgan Kaufmann Publishers, Copyright 2005 Elsevier Inc.
struct Plane3f {
    /// @addr{0x805AF020}
    /// @brief Default non-initializing constructor
    constexpr Plane3f() = default;

    /// @addr{0x805AEF6C}
    /// @brief Constructs a plane from a point on it and its normal
    /// @param point A point on the plane
    /// @param normal The plane's normal
    constexpr Plane3f(const Vector3f &point, const Vector3f &normal) {
        set(point, normal);
    }

    /// @addr{0x805AF330}
    /// @brief Default destructor
    constexpr ~Plane3f() = default;

    /// @addr{0x805AF048}
    /// @brief Sets the plane from a point on it and its normal
    /// @param point A point on the plane
    /// @param normal The plane's normal
    constexpr void set(const Vector3f &point, const Vector3f &normal) {
        n = normal;
        d = -(normal.dot(point));
    }

    /// @addr{0x805AF0F0}
    /// @brief Checks whether a point is on or behind the plane
    /// @param point The point to test
    /// @return Whether the point is on the plane or on the side opposite @ref n
    [[nodiscard]] constexpr bool testPoint(const Vector3f &point) const {
        return d + n.dot(point) <= 0.0f;
    }

    Vector3f n; ///< The plane's normal
    f32 d;      ///< The negated dot product of @ref n and any point on the plane
};

} // namespace Kinoko::EGG
