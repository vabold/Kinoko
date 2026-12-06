#pragma once

#include "egg/math/Math.hh"
#include "egg/math/Vector.hh"

namespace Kinoko::EGG {

/// @brief A quaternion, used to represent 3D rotation
/// @details A quaternion is made of a scalar @ref w and a vector @ref v. For a rotation of angle
/// \f$\theta\f$ around the unit axis \f$\mathbf{a}\f$, \f$w = \cos(\theta/2)\f$ and
/// \f$\mathbf{v} = \mathbf{a}\sin(\theta/2)\f$.
struct Quatf {
#ifdef BUILD_DEBUG
    /// @brief Default constructor
    /// @details In debug builds, @ref w is a signaling NaN so that using an uninitialized
    /// quaternion is caught.
    constexpr Quatf() : w(std::numeric_limits<f32>::signaling_NaN()) {}
#else
    /// @brief Default non-initializing constructor
    constexpr Quatf() = default;
#endif

    /// @brief Constructor
    /// @param w_ The scalar part
    /// @param v_ The vector part
    constexpr Quatf(f32 w_, const Vector3f &v_) : v(v_), w(w_) {}

    /// @brief Constructor
    /// @param w_ The scalar part
    /// @param x_ The vector part's x component
    /// @param y_ The vector part's y component
    /// @param z_ The vector part's z component
    constexpr Quatf(f32 w_, f32 x_, f32 y_, f32 z_) : v(x_, y_, z_), w(w_) {}

    /// @brief Default destructor
    constexpr ~Quatf() = default;

    /// @brief Adds two quaternions component-wise
    /// @param rhs The quaternion to add
    /// @return The sum
    [[nodiscard]] constexpr Quatf operator+(const Quatf &rhs) const {
        return Quatf(w + rhs.w, v + rhs.v);
    }

    /// @brief Adds a quaternion to this one component-wise
    /// @param rhs The quaternion to add
    /// @return A reference to this quaternion
    constexpr Quatf &operator+=(const Quatf &rhs) {
        return *this = *this + rhs;
    }

    /// @brief Multiplies this quaternion by a vector
    /// @param vec The vector, treated as a quaternion with a scalar part of zero
    /// @return The product, `this * vec`
    /// @details See @ref multSwap(const Vector3f &) const for the same product with the additions
    /// in a different order.
    [[nodiscard]] constexpr Quatf operator*(const Vector3f &vec) const {
        Vector3f cross = v.cross(vec);
        Vector3f scale = vec * w;
        return Quatf(-v.dot(vec), cross + scale);
    }

    /// @brief Multiplies each component by a scalar
    /// @param scalar The scalar
    /// @return The scaled quaternion
    [[nodiscard]] constexpr Quatf operator*(f32 scalar) const {
        return Quatf(w * scalar, v * scalar);
    }

    /// @brief Multiplies each component of this quaternion by a scalar
    /// @param scalar The scalar
    /// @return A reference to this quaternion
    constexpr Quatf &operator*=(f32 scalar) {
        return *this = *this * scalar;
    }

    /// @brief Multiplies two quaternions
    /// @param rhs The right-hand quaternion
    /// @return The product, `this * rhs`
    /// @note Though part of this is a vector cross/dot product, FP arithmetic is not associative.
    /// It has to be done in this order.
    [[nodiscard]] constexpr Quatf operator*(const Quatf &rhs) const {
        f32 _w = w * rhs.w - v.x * rhs.v.x - v.y * rhs.v.y - v.z * rhs.v.z;
        f32 _x = v.y * rhs.v.z + (v.x * rhs.w + w * rhs.v.x) - v.z * rhs.v.y;
        f32 _y = v.z * rhs.v.x + (v.y * rhs.w + w * rhs.v.y) - v.x * rhs.v.z;
        f32 _z = v.x * rhs.v.y + (v.z * rhs.w + w * rhs.v.z) - v.y * rhs.v.x;

        return Quatf(_w, _x, _y, _z);
    }

    /// @brief Multiplies this quaternion by another
    /// @param q The right-hand quaternion
    /// @return A reference to this quaternion, now `this * q`
    constexpr Quatf &operator*=(const Quatf &q) {
        return *this = *this * q;
    }

    /// @brief Checks whether two quaternions are equal
    /// @param rhs The other quaternion
    /// @return Whether every component is equal
    [[nodiscard]] constexpr bool operator==(const Quatf &rhs) const {
        return w == rhs.w && v == rhs.v;
    }

    /// @brief Checks whether two quaternions differ
    /// @param rhs The other quaternion
    /// @return Whether any component differs
    [[nodiscard]] constexpr bool operator!=(const Quatf &rhs) const {
        return !(*this == rhs);
    }

    /// @brief Converts the quaternion to a string
    /// @return The components in `x, y, z, w` order, as hex bit patterns and then decimal values
    [[nodiscard]] explicit operator std::string() const {
        return std::format("[0x{:08X}, 0x{:08X}, 0x{:08X}, 0x{:08X}] | [{}, {}, {}, {}]", f2u(v.x),
                f2u(v.y), f2u(v.z), f2u(w), v.x, v.y, v.z, w);
    }

    /// @addr{0x80239E10}
    /// @brief Sets the quaternion from roll, pitch and yaw
    /// @param rpy The roll, pitch and yaw in radians, as the x, y and z components
    constexpr void setRPY(const Vector3f &rpy) {
        *this = FromRPY(rpy.x, rpy.y, rpy.z);
    }

    /// @brief Sets the quaternion from roll, pitch and yaw
    /// @param r The roll, the rotation around the x axis, in radians
    /// @param p The pitch, the rotation around the y axis, in radians
    /// @param y The yaw, the rotation around the z axis, in radians
    /// @details The rotations are applied in roll, pitch, yaw order. This overload avoids
    /// constructing a Vector3f.
    constexpr void setRPY(f32 r, f32 p, f32 y) {
        const f32 cy = Mathf::cos(y * 0.5f);
        const f32 cp = Mathf::cos(p * 0.5f);
        const f32 cr = Mathf::cos(r * 0.5f);
        const f32 sy = Mathf::sin(y * 0.5f);
        const f32 sp = Mathf::sin(p * 0.5f);
        const f32 sr = Mathf::sin(r * 0.5f);

        w = cy * cp * cr + sy * sp * sr;
        v.x = cy * cp * sr - sy * sp * cr;
        v.y = cy * sp * cr + sy * cp * sr;
        v.z = sy * cp * cr - cy * sp * sr;
    }

    /// @addr{0x8023A168}
    /// @brief Scales the quaternion to unit length
    /// @details Leaves the quaternion unchanged if its squared norm is at most `f32` epsilon.
    constexpr void normalise() {
        f32 len = squaredNorm() > std::numeric_limits<f32>::epsilon() ? norm() : 0.0f;

        if (len != 0.0f) {
            f32 inv = 1.0f / len;
            w *= inv;
            v *= inv;
        }
    }

    /// @addr{0x8023A788}
    /// @brief Sets the quaternion to the shortest rotation from one vector to another
    /// @param from The starting direction, as a unit vector
    /// @param to The ending direction, as a unit vector
    /// @details If the vectors point in opposite directions, the rotation is undefined and the
    /// quaternion is set to @ref ident.
    constexpr void makeVectorRotation(const Vector3f &from, const Vector3f &to) {
        f32 t0 = std::max(0.0f, (from.dot(to) + 1) * 2.0f);
        t0 = Mathf::sqrt(t0);

        if (t0 <= std::numeric_limits<f32>::epsilon()) {
            *this = Quatf::ident;
        } else {
            const f32 inv = 1.0f / t0;
            w = t0 * 0.5f;
            v = from.cross(to) * inv;
        }
    }

    /// @brief Computes the conjugate
    /// @return The conjugate, \f$conj(a+bi+cj+dk) = a-bi-cj-dk\f$
    [[nodiscard]] constexpr Quatf conjugate() const {
        return Quatf(w, -v);
    }

    /// @addr{0x8023A2D0}
    /// @brief Rotates a vector by this quaternion
    /// @param vec The vector to rotate
    /// @return The rotated vector, the vector part of `this * vec * conjugate()`
    /// @pre The quaternion must be a unit quaternion
    [[nodiscard]] constexpr Vector3f rotateVector(const Vector3f &vec) const {
        Quatf conj = conjugate();
        Quatf res = *this * vec;
        Quatf ret;

        ret.v.x = (res.v.y * conj.v.z + (res.v.x * conj.w + res.w * conj.v.x)) - res.v.z * conj.v.y;
        ret.v.y = (res.v.z * conj.v.x + (res.v.y * conj.w + res.w * conj.v.y)) - res.v.x * conj.v.z;
        ret.v.z = (res.v.x * conj.v.y + (res.v.z * conj.w + res.w * conj.v.z)) - res.v.y * conj.v.x;

        return ret.v;
    }

    /// @addr{0x8023A404}
    /// @brief Rotates a vector by the inverse of this quaternion
    /// @param vec The vector to rotate
    /// @return The rotated vector, the vector part of `conjugate() * vec * this`
    /// @pre The quaternion must be a unit quaternion
    [[nodiscard]] constexpr Vector3f rotateVectorInv(const Vector3f &vec) const {
        Quatf conj = conjugate();
        Quatf res = conj * vec;
        Quatf ret;

        ret.v.x = (res.v.y * v.z + (res.v.x * w + res.w * v.x)) - res.v.z * v.y;
        ret.v.y = (res.v.z * v.x + (res.v.y * w + res.w * v.y)) - res.v.x * v.z;
        ret.v.z = (res.v.x * v.y + (res.v.z * w + res.w * v.z)) - res.v.y * v.x;

        return ret.v;
    }

    /// @addr{0x8023A5C4}
    /// @brief Spherically interpolates between this quaternion and another
    /// @param q1 The quaternion to interpolate towards
    /// @param t The interpolation factor, where 0 gives this quaternion and 1 gives `q1`
    /// @return The interpolated quaternion
    /// @details Takes the shorter path by flipping `q1` if the dot product is negative. Falls back
    /// to linear interpolation when the quaternions are nearly equal.
    [[nodiscard]] constexpr Quatf slerpTo(const Quatf &q1, f32 t) const {
        constexpr f32 EPSILON = 0.00001f;

        f32 dot_ = std::clamp(dot(q1), -1.0f, 1.0f);
        bool bDot = dot_ < 0.0f;
        dot_ = Mathf::abs(dot_);

        f32 acos = Mathf::acos(dot_);
        f32 sin = Mathf::sin(acos);

        f32 s;
        if (Mathf::abs(sin) < EPSILON) {
            s = 1.0f - t;
        } else {
            f32 invSin = 1.0f / sin;
            f32 tmp0 = t * acos;
            s = invSin * Mathf::sin(acos - tmp0);
            t = invSin * Mathf::sin(tmp0);
        }

        if (bDot) {
            t = -t;
        }

        return Quatf(s * w + t * q1.w, s * v + t * q1.v);
    }

    /// @addr{0x8023A138}
    /// @brief Computes the squared norm
    /// @return \f$this \cdot this = w^2 + x^2 + y^2 + z^2\f$
    [[nodiscard]] constexpr f32 squaredNorm() const {
        return w * w + v.squaredLength();
    }

    /// @brief Computes the norm
    /// @return The quaternion's length
    [[nodiscard]] constexpr f32 norm() const {
        return Mathf::sqrt(squaredNorm());
    }

    /// @brief Computes the dot product
    /// @param q The other quaternion
    /// @return \f$this \cdot q = w \times q.w + x \times q.x + y \times q.y + z \times q.z\f$
    [[nodiscard]] constexpr f32 dot(const Quatf &q) const {
        return w * q.w + v.dot(q.v);
    }

    /// @addr{0x8023A0A0}
    /// @brief Sets the quaternion to a rotation around an axis
    /// @param angle The angle in radians
    /// @param axis The axis, as a unit vector
    constexpr void setAxisRotation(f32 angle, const EGG::Vector3f &axis) {
        const f32 half_angle = angle * 0.5f;
        w = Mathf::cos(half_angle);
        v = axis * Mathf::sin(half_angle);
    }

    /// @brief Multiplies this quaternion by a vector
    /// @param vec The vector, treated as a quaternion with a scalar part of zero
    /// @return The product, `this * vec`
    /// @details Computes the same product as @ref operator*(const Vector3f &) const, but adds the
    /// terms in a different order, so the result can differ in the last bits.
    [[nodiscard]] constexpr Quatf multSwap(const Vector3f &vec) const {
        f32 _w = -(v.dot(vec));
        f32 _x = (w * vec.x + v.y * vec.z) - v.z * vec.y;
        f32 _y = (w * vec.y + v.z * vec.x) - v.x * vec.z;
        f32 _z = (w * vec.z + v.x * vec.y) - v.y * vec.x;

        return Quatf(_w, _x, _y, _z);
    }

    /// @brief Reads the quaternion from a stream
    /// @param stream The stream to read from
    /// @details Reads the vector part, then the scalar part.
    void read(Stream &stream) {
        v.read(stream);
        w = stream.read_f32();
    }

    /// @brief Creates a quaternion from roll, pitch and yaw
    /// @param rpy The roll, pitch and yaw in radians, as the x, y and z components
    /// @return The quaternion
    [[nodiscard]] static constexpr Quatf FromRPY(const EGG::Vector3f &rpy) {
        Quatf ret;
        ret.setRPY(rpy);
        return ret;
    }

    /// @brief Creates a quaternion from roll, pitch and yaw
    /// @param r The roll in radians
    /// @param p The pitch in radians
    /// @param y The yaw in radians
    /// @return The quaternion
    /// @details This overload avoids constructing a Vector3f.
    [[nodiscard]] static constexpr Quatf FromRPY(f32 r, f32 p, f32 y) {
        Quatf ret;
        ret.setRPY(r, p, y);
        return ret;
    }

    Vector3f v; ///< The vector part
    f32 w;      ///< The scalar part

    /// @brief The identity quaternion, which represents no rotation
    static const Quatf ident;
};

inline constexpr Quatf Quatf::ident = Quatf(1.0f, Vector3f::zero);

} // namespace Kinoko::EGG
