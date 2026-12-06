#pragma once

#include "egg/math/Vector.hh"

namespace Kinoko::EGG {

/// @brief An axis-aligned bounding rectangle
struct BoundBox2f {
    /// @addr{0x802145C0}
    /// @brief Default non-initializing constructor
    constexpr BoundBox2f() = default;

    /// @brief Default destructor
    constexpr ~BoundBox2f() = default;

    /// @addr{0x802145F0}
    /// @brief Resets the box so that it contains no points
    /// @details Sets @ref min to the largest `f32` and @ref max to the smallest, so that the first
    /// point used to grow the box replaces both corners.
    constexpr void resetBound() {
        min.set(std::numeric_limits<f32>::max());
        max.set(-std::numeric_limits<f32>::max());
    }

    /// @beginSetters

    /// @brief Sets both corners
    /// @param vMin The minimum corner
    /// @param vMax The maximum corner
    constexpr void setDirect(const Vector2f &vMin, const Vector2f &vMax) {
        max = vMax;
        min = vMin;
    }

    /// @brief Sets the minimum corner
    /// @param v The minimum corner
    constexpr void setMin(const Vector2f &v) {
        min = v;
    }

    /// @brief Sets the maximum corner
    /// @param v The maximum corner
    constexpr void setMax(const Vector2f &v) {
        max = v;
    }

    /// @endSetters

    Vector2f min; ///< The corner with the smallest coordinates
    Vector2f max; ///< The corner with the largest coordinates
};

/// @brief An axis-aligned bounding cuboid
struct BoundBox3f {
    /// @brief Default non-initializing constructor
    constexpr BoundBox3f() = default;

    /// @brief Default destructor
    constexpr ~BoundBox3f() = default;

    /// @brief Resets the box so that it contains no points
    /// @details Sets @ref min to the largest `f32` and @ref max to the smallest, so that the first
    /// point used to grow the box replaces both corners.
    constexpr void resetBound() {
        min.set(std::numeric_limits<f32>::max());
        max.set(-std::numeric_limits<f32>::max());
    }

    /// @brief Sets both corners to the origin
    constexpr void setZero() {
        min.setZero();
        max.setZero();
    }

    /// @beginSetters

    /// @brief Sets both corners
    /// @param vMin The minimum corner
    /// @param vMax The maximum corner
    constexpr void setDirect(const Vector3f &vMin, const Vector3f &vMax) {
        max = vMax;
        min = vMin;
    }

    /// @brief Sets the minimum corner
    /// @param v The minimum corner
    constexpr void setMin(const Vector3f &v) {
        min = v;
    }

    /// @brief Sets the maximum corner
    /// @param v The maximum corner
    constexpr void setMax(const Vector3f &v) {
        max = v;
    }

    /// @endSetters

    Vector3f min; ///< The corner with the smallest coordinates
    Vector3f max; ///< The corner with the largest coordinates
};

} // namespace Kinoko::EGG
