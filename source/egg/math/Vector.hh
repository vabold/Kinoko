#pragma once

#include "egg/math/Math.hh"

#include "egg/util/Stream.hh"

#include <format>

namespace Kinoko::EGG {

/// @brief A 2D float vector
struct Vector2f {
#ifdef BUILD_DEBUG
    /// @brief Default constructor
    /// @details In debug builds, the components are signaling NaNs so that using an uninitialized
    /// vector is caught.
    constexpr Vector2f()
        : x(std::numeric_limits<f32>::signaling_NaN()),
          y(std::numeric_limits<f32>::signaling_NaN()) {}
#else
    /// @brief Default non-initializing constructor
    constexpr Vector2f() = default;
#endif

    /// @brief Constructor
    /// @param x_ The x component
    /// @param y_ The y component
    constexpr Vector2f(f32 x_, f32 y_) : x(x_), y(y_) {}

    /// @brief Default destructor
    constexpr ~Vector2f() = default;

    /// @brief Sets both components to the same value
    /// @param val The value
    constexpr void set(f32 val) {
        x = y = val;
    }

    /// @brief Negates the vector
    /// @return The vector with both components negated
    [[nodiscard]] constexpr Vector2f operator-() const {
        return Vector2f(-x, -y);
    }

    /// @brief Subtracts two vectors component-wise
    /// @param rhs The vector to subtract
    /// @return The difference
    [[nodiscard]] constexpr Vector2f operator-(const Vector2f &rhs) const {
        return Vector2f(x - rhs.x, y - rhs.y);
    }

    /// @brief Adds two vectors component-wise
    /// @param rhs The vector to add
    /// @return The sum
    [[nodiscard]] constexpr Vector2f operator+(const Vector2f &rhs) const {
        return Vector2f(x + rhs.x, y + rhs.y);
    }

    /// @brief Adds a vector to this one component-wise
    /// @param rhs The vector to add
    /// @return A reference to this vector
    constexpr Vector2f &operator+=(const Vector2f &rhs) {
        return *this = *this + rhs;
    }

    /// @brief Multiplies each component by a scalar
    /// @param scalar The scalar
    /// @return The scaled vector
    [[nodiscard]] constexpr Vector2f operator*(const f32 scalar) const {
        return Vector2f(x * scalar, y * scalar);
    }

    /// @brief Multiplies each component of this vector by a scalar
    /// @param scalar The scalar
    /// @return A reference to this vector
    constexpr Vector2f &operator*=(const f32 scalar) {
        return *this = *this * scalar;
    }

    /// @brief Multiplies each component of a vector by a scalar, with the scalar on the left
    /// @param scalar The scalar
    /// @param rhs The vector
    /// @return The scaled vector
    [[nodiscard]] friend constexpr Vector2f operator*(f32 scalar, const Vector2f &rhs) {
        return Vector2f(scalar * rhs.x, scalar * rhs.y);
    }

    /// @brief Computes the 2D cross product
    /// @param rhs The other vector
    /// @return The z component of the 3D cross product of the two vectors
    [[nodiscard]] constexpr f32 cross(const Vector2f &rhs) const {
        return x * rhs.y - y * rhs.x;
    }

    /// @brief Computes the dot product
    /// @param rhs The other vector
    /// @return The dot product
    [[nodiscard]] constexpr f32 dot(const Vector2f &rhs) const {
        return x * rhs.x + y * rhs.y;
    }

    /// @brief Computes the dot product of the vector with itself
    /// @return The squared length
    [[nodiscard]] constexpr f32 dot() const {
        return x * x + y * y;
    }

    /// @brief Computes the length
    /// @return The length, or zero if the squared length is at most `f32` epsilon
    [[nodiscard]] constexpr f32 length() const {
        return dot() > std::numeric_limits<f32>::epsilon() ? Mathf::sqrt(dot()) : 0.0f;
    }

    /// @addr{0x80243A00}
    /// @brief Scales the vector to unit length
    /// @return The length before normalising
    /// @details Leaves the vector unchanged if @ref length() returns zero.
    constexpr f32 normalise() {
        f32 len = length();
        if (len != 0.0f) {
            *this = *this * (1.0f / len);
        }

        return len;
    }

    /// @addr{0x80243A78}
    /// @brief Scales the vector to unit length using @ref Mathf::frsqrt()
    /// @details Leaves the vector unchanged if its squared length is at most `f32` epsilon.
    constexpr void normalise2() {
        f32 sqLen = dot();
        if (sqLen > std::numeric_limits<f32>::epsilon()) {
            *this *= EGG::Mathf::frsqrt(sqLen);
        }
    }

    /// @brief Reads the vector from a stream
    /// @param stream The stream to read 8 bytes from
    void read(Stream &stream) {
        x = stream.read_f32();
        y = stream.read_f32();
    }

    f32 x; ///< The x component
    f32 y; ///< The y component

    /// @addr{0x80386F78}
    /// @brief The zero vector
    static const Vector2f zero;

    /// @addr{0x80386F80}
    /// @brief The unit vector along the x axis
    static const Vector2f ex;

    /// @addr{0x80386F88}
    /// @brief The unit vector along the y axis
    static const Vector2f ey;
};

inline constexpr Vector2f Vector2f::zero = Vector2f(0.0f, 0.0f);
inline constexpr Vector2f Vector2f::ex = Vector2f(1.0f, 0.0f);
inline constexpr Vector2f Vector2f::ey = Vector2f(0.0f, 1.0f);

/// @brief A 3D float vector
struct Vector3f {
#ifdef BUILD_DEBUG
    /// @brief Default constructor
    /// @details In debug builds, the components are signaling NaNs so that using an uninitialized
    /// vector is caught.
    constexpr Vector3f()
        : x(std::numeric_limits<f32>::signaling_NaN()),
          y(std::numeric_limits<f32>::signaling_NaN()),
          z(std::numeric_limits<f32>::signaling_NaN()) {}
#else
    /// @brief Default non-initializing constructor
    constexpr Vector3f() = default;
#endif

    /// @brief Constructor
    /// @param x_ The x component
    /// @param y_ The y component
    /// @param z_ The z component
    constexpr Vector3f(f32 x_, f32 y_, f32 z_) : x(x_), y(y_), z(z_) {}

    /// @brief Default destructor
    /// @details Defining the destructor in the header keeps the struct trivially destructible.
    constexpr ~Vector3f() = default;

    /// @brief Sets every component to zero
    constexpr void setZero() {
        set(0.0f);
    }

    /// @brief Sets every component to the same value
    /// @param val The value
    constexpr void set(f32 val) {
        x = y = z = val;
    }

    /// @brief Negates the vector
    /// @return The vector with every component negated
    [[nodiscard]] constexpr Vector3f operator-() const {
        return Vector3f(-x, -y, -z);
    }

    /// @brief Subtracts two vectors component-wise
    /// @param rhs The vector to subtract
    /// @return The difference
    [[nodiscard]] constexpr Vector3f operator-(const Vector3f &rhs) const {
        return Vector3f(x - rhs.x, y - rhs.y, z - rhs.z);
    }

    /// @brief Subtracts a vector from this one component-wise
    /// @param rhs The vector to subtract
    /// @return A reference to this vector
    constexpr Vector3f &operator-=(const Vector3f &rhs) {
        return *this = *this - rhs;
    }

    /// @brief Adds two vectors component-wise
    /// @param rhs The vector to add
    /// @return The sum
    [[nodiscard]] constexpr Vector3f operator+(const Vector3f &rhs) const {
        return Vector3f(x + rhs.x, y + rhs.y, z + rhs.z);
    }

    /// @brief Adds a vector to this one component-wise
    /// @param rhs The vector to add
    /// @return A reference to this vector
    constexpr Vector3f &operator+=(const Vector3f &rhs) {
        return *this = *this + rhs;
    }

    /// @brief Adds a scalar to each component
    /// @param val The scalar
    /// @return The sum
    [[nodiscard]] constexpr Vector3f operator+(f32 val) const {
        return Vector3f(x + val, y + val, z + val);
    }

    /// @brief Adds a scalar to each component of this vector
    /// @param val The scalar
    /// @return A reference to this vector
    constexpr Vector3f &operator+=(f32 val) {
        return *this = *this + val;
    }

    /// @brief Multiplies two vectors component-wise
    /// @param rhs The other vector
    /// @return The component-wise product
    [[nodiscard]] constexpr Vector3f operator*(const Vector3f &rhs) const {
        return Vector3f(x * rhs.x, y * rhs.y, z * rhs.z);
    }

    /// @brief Multiplies each component by a scalar
    /// @param scalar The scalar
    /// @return The scaled vector
    [[nodiscard]] constexpr Vector3f operator*(f32 scalar) const {
        return Vector3f(x * scalar, y * scalar, z * scalar);
    }

    /// @brief Multiplies each component of a vector by a scalar, with the scalar on the left
    /// @param scalar The scalar
    /// @param rhs The vector
    /// @return The scaled vector
    [[nodiscard]] friend constexpr Vector3f operator*(f32 scalar, const Vector3f &rhs) {
        return rhs * scalar;
    }

    /// @brief Multiplies each component of this vector by a scalar
    /// @param scalar The scalar
    /// @return A reference to this vector
    constexpr Vector3f &operator*=(f32 scalar) {
        return *this = *this * scalar;
    }

    /// @brief Divides each component by a scalar
    /// @param scalar The scalar
    /// @return The divided vector
    [[nodiscard]] constexpr Vector3f operator/(f32 scalar) const {
        return Vector3f(x / scalar, y / scalar, z / scalar);
    }

    /// @brief Divides each component of this vector by a scalar
    /// @param scalar The scalar
    /// @return A reference to this vector
    constexpr Vector3f &operator/=(f32 scalar) {
        return *this = *this / scalar;
    }

    /// @brief Checks whether two vectors are equal
    /// @param rhs The other vector
    /// @return Whether every component is equal
    [[nodiscard]] constexpr bool operator==(const Vector3f &rhs) const {
        return x == rhs.x && y == rhs.y && z == rhs.z;
    }

    /// @brief Checks whether two vectors differ
    /// @param rhs The other vector
    /// @return Whether any component differs
    [[nodiscard]] constexpr bool operator!=(const Vector3f &rhs) const {
        return !(*this == rhs);
    }

    /// @brief Converts the vector to a string
    /// @return The components as hex bit patterns and then decimal values
    [[nodiscard]] explicit operator std::string() const {
        return std::format("[0x{:08X}, 0x{:08X}, 0x{:08X}] | [{}, {}, {}]", f2u(x), f2u(y), f2u(z),
                x, y, z);
    }

    /// @addr{0x80214968}
    /// @brief Computes the cross product
    /// @param rhs The right-hand vector
    /// @return The cross product, `this.cross(rhs)`
    [[nodiscard]] constexpr Vector3f cross(const Vector3f &rhs) const {
        return Vector3f(y * rhs.z - z * rhs.y, z * rhs.x - x * rhs.z, x * rhs.y - y * rhs.x);
    }

    /// @brief Computes the dot product of the vector with itself
    /// @return The squared length
    [[nodiscard]] constexpr f32 squaredLength() const {
        return x * x + y * y + z * z;
    }

    /// @brief Computes the dot product
    /// @param rhs The other vector
    /// @return The dot product
    [[nodiscard]] constexpr f32 dot(const Vector3f &rhs) const {
        return x * rhs.x + y * rhs.y + z * rhs.z;
    }

    /// @brief Computes the length
    /// @return The square root of @ref squaredLength()
    [[nodiscard]] constexpr f32 length() const {
        return Mathf::sqrt(squaredLength());
    }

    /// @addr{0x8019AC68}
    /// @brief Computes the length, with the fused multiply-add of the paired-singles version
    /// @return The length
    [[nodiscard]] constexpr f32 ps_length() const {
        f32 dot = Mathf::fma(z, z, x * x + y * y);
        return dot == 0.0f ? 0.0f : Mathf::sqrt(dot);
    }

    /// @addr{0x805AEB88}
    /// @brief Projects this vector onto another
    /// @param rhs The vector to project onto, as a unit vector
    /// @return The component of this vector parallel to `rhs`
    [[nodiscard]] constexpr Vector3f proj(const Vector3f &rhs) const {
        return rhs * rhs.dot(*this);
    }

    /// @addr{0x805AEBD0}
    /// @brief Computes the rejection of this vector from another
    /// @param rhs The vector to reject from, as a unit vector
    /// @return The component of this vector perpendicular to `rhs`
    [[nodiscard]] constexpr Vector3f rej(const Vector3f &rhs) const {
        return *this - proj(rhs);
    }

    /// @addr{0x805AEC24}
    /// @brief Computes both the projection onto and the rejection from another vector
    /// @param rhs The other vector, as a unit vector
    /// @return The results of @ref proj() and @ref rej()
    [[nodiscard]] constexpr std::pair<Vector3f, Vector3f> projAndRej(const Vector3f &rhs) const {
        return std::pair(proj(rhs), rej(rhs));
    }

    /// @brief Computes the absolute value of each component
    /// @return The vector of absolute values
    [[nodiscard]] constexpr Vector3f abs() const {
        return Vector3f(Mathf::abs(x), Mathf::abs(y), Mathf::abs(z));
    }

    /// @brief Computes the squared distance between two points
    /// @param rhs The other point
    /// @return The squared distance
    [[nodiscard]] constexpr f32 sqDistance(const Vector3f &rhs) const {
        return (*this - rhs).squaredLength();
    }

    /// @addr{0x806A62A4}
    /// @brief Multiplies the vector by the reciprocal of a scalar
    /// @param val The scalar
    /// @return The scaled vector
    /// @details This can differ from @ref operator/() in the last bits.
    [[nodiscard]] constexpr EGG::Vector3f multInv(f32 val) const {
        return *this * (1.0f / val);
    }

    /// @brief Computes the dot product of the vector with itself, as the paired-singles version
    /// does
    /// @return The squared length
    [[nodiscard]] constexpr f32 ps_dot() const {
        return ps_dot(*this);
    }

    /// @addr{0x8019ACAC}
    /// @brief Computes the dot product, as the paired-singles version does
    /// @param rhs The other vector
    /// @return The dot product
    [[nodiscard]] constexpr f32 ps_dot(const Vector3f &rhs) const {
        return Mathf::fma(x, rhs.x, y * rhs.y) + z * rhs.z;
    }

    /// @brief Computes the squared length, as the paired-singles version does
    /// @return The squared length
    /// @details Differs from @ref ps_dot() in which operands are fused.
    [[nodiscard]] constexpr f32 ps_squareMag() const {
        return Mathf::fma(z, z, x * x) + y * y;
    }

    /// @addr{0x80243ADC}
    /// @brief Scales the vector to unit length
    /// @return The length before normalising, or zero if the vector was left unchanged
    /// @details Leaves the vector unchanged if its squared length is at most `f32` epsilon.
    constexpr f32 normalise() {
        f32 len = 0.0f;

        if (squaredLength() > std::numeric_limits<f32>::epsilon()) {
            len = length();
            *this *= (1.0f / len);
        }

        return len;
    }

    /// @addr{0x8019AC24}
    /// @brief Computes the unit vector, as the paired-singles version does
    /// @return The vector scaled by the @ref Mathf::frsqrt() of @ref ps_squareMag()
    /// @pre The vector must not be zero
    [[nodiscard]] constexpr EGG::Vector3f ps_normalize() const {
        return *this * EGG::Mathf::frsqrt(ps_squareMag());
    }

    /// @addr{0x80793F04}
    /// @brief Computes the length and the unit vector, as the paired-singles version does
    /// @return The @ref ps_length(), and the unit vector or @ref zero if the length isn't positive
    [[nodiscard]] constexpr std::pair<f32, EGG::Vector3f> ps_normalized() const {
        f32 mag = ps_length();
        if (mag <= 0.0f) {
            return std::make_pair(mag, EGG::Vector3f::zero);
        }

        return std::make_pair(mag, *this * (1.0f / mag));
    }

    /// @addr{0x80243B6C}
    /// @brief Scales the vector to unit length using @ref Mathf::frsqrt()
    /// @details Leaves the vector unchanged if its squared length is at most `f32` epsilon.
    constexpr void normalise2() {
        f32 sqLen = squaredLength();
        if (sqLen > std::numeric_limits<f32>::epsilon()) {
            *this *= Mathf::frsqrt(sqLen);
        }
    }

    /// @addr{0x80085580}
    /// @brief Computes the component-wise maximum of two vectors
    /// @param rhs The other vector
    /// @return The vector of the larger components
    [[nodiscard]] constexpr Vector3f maximize(const Vector3f &rhs) const {
        Vector3f out;

        out.x = x > rhs.x ? x : rhs.x;
        out.y = y > rhs.y ? y : rhs.y;
        out.z = z > rhs.z ? z : rhs.z;

        return out;
    }

    /// @addr{0x800855C0}
    /// @brief Computes the component-wise minimum of two vectors
    /// @param rhs The other vector
    /// @return The vector of the smaller components
    [[nodiscard]] constexpr Vector3f minimize(const Vector3f &rhs) const {
        Vector3f out;

        out.x = x < rhs.x ? x : rhs.x;
        out.y = y < rhs.y ? y : rhs.y;
        out.z = z < rhs.z ? z : rhs.z;

        return out;
    }

    /// @addr{0x8019ADE0}
    /// @brief Computes the squared distance between two points, as the paired-singles version does
    /// @param rhs The other point
    /// @return The squared distance
    [[nodiscard]] constexpr f32 ps_sqDistance(const Vector3f &rhs) const {
        return (*this - rhs).ps_dot();
    }

    /// @addr{0x805AE9EC}
    /// @brief Computes the component of this vector perpendicular to another
    /// @param rhs The other vector, as a unit vector
    /// @param normalise Whether to normalise the result
    /// @return `rhs.cross(*this).cross(rhs)`, or @ref zero if the two vectors are parallel
    /// @details The result lies in the plane spanned by the two vectors. Only exactly parallel unit
    /// vectors, whose dot product is 1 or -1, return @ref zero.
    [[nodiscard]] constexpr Vector3f perpInPlane(const EGG::Vector3f &rhs, bool normalise) const {
        if (Mathf::abs(dot(rhs)) == 1.0f) {
            return EGG::Vector3f::zero;
        }

        f32 _x = (rhs.z * x - rhs.x * z) * rhs.z - (rhs.x * y - rhs.y * x) * rhs.y;
        f32 _y = (rhs.x * y - rhs.y * x) * rhs.x - (rhs.y * z - rhs.z * y) * rhs.z;
        f32 _z = (rhs.y * z - rhs.z * y) * rhs.y - (rhs.z * x - rhs.x * z) * rhs.x;

        EGG::Vector3f ret(_x, _y, _z);

        if (normalise) {
            ret.normalise();
        }

        return ret;
    }

    /// @brief Linearly interpolates between this vector and another
    /// @param t The interpolation factor, where 0 gives this vector and 1 gives `v`
    /// @param v The vector to interpolate towards
    /// @return The interpolated vector
    /// @details This function exists in multiple different translation units. Rather than re-define
    /// this function in multiple places, we move the implementation here for Kinoko.
    [[nodiscard]] constexpr EGG::Vector3f interpolate(f32 t, const EGG::Vector3f &v) const {
        return *this + (v - *this) * t;
    }

    /// @brief Reads the vector from a stream
    /// @param stream The stream to read 12 bytes from
    void read(Stream &stream) {
        x = stream.read_f32();
        y = stream.read_f32();
        z = stream.read_f32();
    }

    f32 x; ///< The x component
    f32 y; ///< The y component
    f32 z; ///< The z component

    /// @addr{0x80384BA0}
    /// @brief The zero vector
    static const Vector3f zero;

    /// @brief The vector with every component set to one
    /// @note This isn't a unit vector.
    static const Vector3f unit;

    /// @addr{0x80384BB8}
    /// @brief The unit vector along the x axis
    static const Vector3f ex;

    /// @addr{0x80384BD0}
    /// @brief The unit vector along the y axis
    static const Vector3f ey;

    /// @addr{0x80384BE8}
    /// @brief The unit vector along the z axis
    static const Vector3f ez;

    /// @addr{0x809C3C04}
    /// @brief The vector with every component set to infinity
    static const Vector3f inf;
};

inline constexpr Vector3f Vector3f::zero = Vector3f(0.0f, 0.0f, 0.0f);
inline constexpr Vector3f Vector3f::unit = Vector3f(1.0f, 1.0f, 1.0f);
inline constexpr Vector3f Vector3f::ex = Vector3f(1.0f, 0.0f, 0.0f);
inline constexpr Vector3f Vector3f::ey = Vector3f(0.0f, 1.0f, 0.0f);
inline constexpr Vector3f Vector3f::ez = Vector3f(0.0f, 0.0f, 1.0f);
inline constexpr Vector3f Vector3f::inf = Vector3f(std::numeric_limits<f32>::infinity(),
        std::numeric_limits<f32>::infinity(), std::numeric_limits<f32>::infinity());

} // namespace Kinoko::EGG
