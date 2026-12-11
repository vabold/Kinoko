#pragma once

#include "egg/math/Quat.hh"

namespace Kinoko::EGG {

/// @brief A 3x4 matrix, used as an affine transform
/// @details The left 3x3 portion holds the rotation and scale, and column 3 holds the translation.
/// Vectors are column vectors, so the matrix is applied as `M * v`.
class Matrix34f {
public:
#ifdef BUILD_DEBUG
    /// @brief Default constructor
    /// @details In debug builds, every element is a signaling NaN so that using an uninitialized
    /// matrix is caught.
    constexpr Matrix34f() {
        a.fill(std::numeric_limits<f32>::signaling_NaN());
    }
#else
    /// @brief Default non-initializing constructor
    constexpr Matrix34f() = default;
#endif

    /// @brief Constructor, taking the elements in row-major order
    /// @param _e00 The element at row 0, column 0
    /// @param _e01 The element at row 0, column 1
    /// @param _e02 The element at row 0, column 2
    /// @param _e03 The element at row 0, column 3
    /// @param _e10 The element at row 1, column 0
    /// @param _e11 The element at row 1, column 1
    /// @param _e12 The element at row 1, column 2
    /// @param _e13 The element at row 1, column 3
    /// @param _e20 The element at row 2, column 0
    /// @param _e21 The element at row 2, column 1
    /// @param _e22 The element at row 2, column 2
    /// @param _e23 The element at row 2, column 3
    constexpr Matrix34f(f32 _e00, f32 _e01, f32 _e02, f32 _e03, f32 _e10, f32 _e11, f32 _e12,
            f32 _e13, f32 _e20, f32 _e21, f32 _e22, f32 _e23)
        : a{{_e00, _e01, _e02, _e03, _e10, _e11, _e12, _e13, _e20, _e21, _e22, _e23}} {}

    /// @brief Default destructor
    constexpr ~Matrix34f() = default;

    /// @brief Checks whether two matrices are equal
    /// @param rhs The other matrix
    /// @return Whether every element is equal
    [[nodiscard]] constexpr bool operator==(const Matrix34f &rhs) const {
        return mtx == rhs.mtx;
    }

    /// @brief Accesses an element
    /// @param row The row
    /// @param col The column
    /// @return A reference to the element
    [[nodiscard]] constexpr f32 &operator[](size_t row, size_t col) {
        return mtx[row][col];
    }

    /// @brief Gets an element
    /// @param row The row
    /// @param col The column
    /// @return The element
    [[nodiscard]] constexpr f32 operator[](size_t row, size_t col) const {
        return mtx[row][col];
    }

    /// @addr{0x80230118}
    /// @brief Sets the matrix from a rotation and a translation
    /// @param q The rotation, as a unit quaternion
    /// @param t The translation
    constexpr void makeQT(const Quatf &q, const Vector3f &t) {
        makeQ(q);
        setBase(3, t);
    }

    /// @addr{0x8023030C}
    /// @brief Sets the matrix to a rotation
    /// @param q The rotation, as a unit quaternion
    /// @details Sets the translation to zero.
    constexpr void makeQ(const Quatf &q) {
        f32 yy = 2.0f * q.v.y * q.v.y;
        f32 zz = 2.0f * q.v.z * q.v.z;
        f32 xx = 2.0f * q.v.x * q.v.x;
        f32 xy = 2.0f * q.v.x * q.v.y;
        f32 xz = 2.0f * q.v.x * q.v.z;
        f32 yz = 2.0f * q.v.y * q.v.z;
        f32 wz = 2.0f * q.w * q.v.z;
        f32 wx = 2.0f * q.w * q.v.x;
        f32 wy = 2.0f * q.w * q.v.y;

        mtx[0][0] = 1.0f - yy - zz;
        mtx[0][1] = xy - wz;
        mtx[0][2] = xz + wy;

        mtx[1][0] = xy + wz;
        mtx[1][1] = 1.0f - xx - zz;
        mtx[1][2] = yz - wx;

        mtx[2][0] = xz - wy;
        mtx[2][1] = yz + wx;
        mtx[2][2] = 1.0f - xx - yy;

        mtx[0][3] = 0.0f;
        mtx[1][3] = 0.0f;
        mtx[2][3] = 0.0f;
    }

    /// @addr{0x8022FE14}
    /// @brief Sets the matrix from Euler angles and a translation
    /// @param r The rotations around the x, y and z axes in radians, applied in x, y, z order
    /// @param t The translation
    constexpr void makeRT(const Vector3f &r, const Vector3f &t) {
        makeR(r);
        setBase(3, t);
    }

    /// @addr{0x8022FF98}
    /// @brief Sets the matrix to a rotation from Euler angles
    /// @param r The rotations around the x, y and z axes in radians, applied in x, y, z order
    /// @details Sets the translation to zero.
    constexpr void makeR(const Vector3f &r) {
        EGG::Vector3f s = EGG::Vector3f(Mathf::sin(r.x), Mathf::sin(r.y), Mathf::sin(r.z));
        EGG::Vector3f c = EGG::Vector3f(Mathf::cos(r.x), Mathf::cos(r.y), Mathf::cos(r.z));

        const f32 c0_c2 = c.x * c.z;
        const f32 s0_s1 = s.x * s.y;
        const f32 c0_s2 = c.x * s.z;

        mtx[0][0] = (c.y * c.z);
        mtx[1][0] = (c.y * s.z);
        mtx[2][0] = (-s.y);

        mtx[0][1] = (s0_s1 * c.z) - c0_s2;
        mtx[1][1] = (s0_s1 * s.z) + c0_c2;
        mtx[2][1] = (s.x * c.y);

        mtx[0][2] = (c0_c2 * s.y) + (s.x * s.z);
        mtx[1][2] = (c0_s2 * s.y) - (s.x * c.z);
        mtx[2][2] = (c.x * c.y);

        mtx[0][3] = 0.0f;
        mtx[1][3] = 0.0f;
        mtx[2][3] = 0.0f;
    }

    /// @addr{0x80230280}
    /// @brief Sets the matrix to a scale
    /// @param s The scale along the x, y and z axes
    /// @details Sets every other element, including the translation, to zero.
    constexpr void makeS(const Vector3f &s) {
        makeZero();
        mtx[0][0] = s.x;
        mtx[1][1] = s.y;
        mtx[2][2] = s.z;
    }

    /// @addr{0x802302C4}
    /// @brief Sets the matrix to a translation
    /// @param t The translation
    /// @details Sets the 3x3 portion to the identity.
    constexpr void makeT(const Vector3f &t) {
        mtx[0][0] = 1.0f;
        mtx[0][1] = 0.0f;
        mtx[0][2] = 0.0f;
        mtx[1][0] = 0.0f;
        mtx[1][1] = 1.0f;
        mtx[1][2] = 0.0f;
        mtx[2][0] = 0.0f;
        mtx[2][1] = 0.0f;
        mtx[2][2] = 1.0f;
        setBase(3, t);
    }

    /// @brief Sets every element to zero
    constexpr void makeZero() {
        *this = zero;
    }

    /// @addr{0x805AE7B4}
    /// @brief Sets the 3x3 portion to an orthonormal basis for a local coordinate system
    /// @param forward The forward axis of the local coordinate system, as a unit vector
    /// @param up The reference up axis from an existing coordinate system
    /// @details In a vector's orthogonal space, there are infinitely many vector pairs orthogonal
    /// to each other. To specify a particular pair and create a local coordinate system, a
    /// reference up vector from an existing coordinate system is provided. Columns 0, 1 and 2
    /// become the right, up and forward axes. The translation is unchanged.
    constexpr void makeOrthonormalBasis(const Vector3f &forward, const Vector3f &up) {
        Vector3f x = up.cross(forward);
        x.normalise();
        Vector3f y = forward.cross(x);
        y.normalise();

        setBase(0, x);
        setBase(1, y);
        setBase(2, forward);
    }

    /// @addr{0x80537740}
    /// @brief Sets the matrix to an orthonormal basis for a local coordinate system
    /// @param forward The forward axis of the local coordinate system
    /// @param up The reference up axis from an existing coordinate system
    /// @details Like @ref makeOrthonormalBasis(), but normalises `forward` itself, normalises with
    /// @ref Mathf::frsqrt(), and sets the translation to zero.
    constexpr void makeOrthonormalBasisLocal(Vector3f forward, Vector3f up) {
        forward.normalise2();
        EGG::Vector3f right = up.cross(forward);
        right.normalise2();
        up = forward.cross(right);

        setBase(3, EGG::Vector3f::zero);
        setBase(0, right);
        setBase(1, up);
        setBase(2, forward);
    }

    /// @addr{0x802303BC}
    /// @brief Sets the matrix to a rotation around an axis
    /// @param angle The angle in radians
    /// @param axis The axis, as a unit vector
    /// @details Sets the translation to zero.
    constexpr void setAxisRotation(f32 angle, const EGG::Vector3f &axis) {
        EGG::Quatf q;
        q.setAxisRotation(angle, axis);
        makeQ(q);
    }

    /// @brief Multiplies the first three elements of a row component-wise by a vector
    /// @param rowIdx The row
    /// @param row The vector
    constexpr void mulRow33(size_t rowIdx, const Vector3f &row) {
        mtx[rowIdx][0] *= row.x;
        mtx[rowIdx][1] *= row.y;
        mtx[rowIdx][2] *= row.z;
    }

    /// @brief Sets a column
    /// @param col The column, where 3 is the translation
    /// @param base The column's new values
    constexpr void setBase(size_t col, const Vector3f &base) {
        mtx[0][col] = base.x;
        mtx[1][col] = base.y;
        mtx[2][col] = base.z;
    }

    /// @addr{0x80230410} @addr{0x80199D64}
    /// @brief Multiplies two affine transforms
    /// @param rhs The right-hand matrix
    /// @return The product, `this * rhs`, which applies `rhs` and then this matrix
    /// @details Uses fused multiply-adds to match the paired-singles version.
    [[nodiscard]] constexpr Matrix34f multiplyTo(const Matrix34f &rhs) const {
        Matrix34f mat;

        mat[0, 0] = Mathf::fma(rhs[2, 0], mtx[0][2],
                Mathf::fma(rhs[1, 0], mtx[0][1], rhs[0, 0] * mtx[0][0]));
        mat[0, 1] = Mathf::fma(rhs[2, 1], mtx[0][2],
                Mathf::fma(rhs[1, 1], mtx[0][1], rhs[0, 1] * mtx[0][0]));
        mat[1, 0] = Mathf::fma(rhs[2, 0], mtx[1][2],
                Mathf::fma(rhs[1, 0], mtx[1][1], rhs[0, 0] * mtx[1][0]));
        mat[1, 1] = Mathf::fma(rhs[2, 1], mtx[1][2],
                Mathf::fma(rhs[1, 1], mtx[1][1], rhs[0, 1] * mtx[1][0]));
        mat[0, 2] = Mathf::fma(rhs[2, 2], mtx[0][2],
                Mathf::fma(rhs[1, 2], mtx[0][1], rhs[0, 2] * mtx[0][0]));
        mat[0, 3] = Mathf::fma(1.0f, mtx[0][3],
                Mathf::fma(rhs[2, 3], mtx[0][2],
                        Mathf::fma(rhs[1, 3], mtx[0][1], rhs[0, 3] * mtx[0][0])));
        mat[1, 2] = Mathf::fma(rhs[2, 2], mtx[1][2],
                Mathf::fma(rhs[1, 2], mtx[1][1], rhs[0, 2] * mtx[1][0]));
        mat[1, 3] = Mathf::fma(1.0f, mtx[1][3],
                Mathf::fma(rhs[2, 3], mtx[1][2],
                        Mathf::fma(rhs[1, 3], mtx[1][1], rhs[0, 3] * mtx[1][0])));
        mat[2, 0] = Mathf::fma(rhs[2, 0], mtx[2][2],
                Mathf::fma(rhs[1, 0], mtx[2][1], rhs[0, 0] * mtx[2][0]));
        mat[2, 1] = Mathf::fma(rhs[2, 1], mtx[2][2],
                Mathf::fma(rhs[1, 1], mtx[2][1], rhs[0, 1] * mtx[2][0]));
        mat[2, 2] = Mathf::fma(rhs[2, 2], mtx[2][2],
                Mathf::fma(rhs[1, 2], mtx[2][1], rhs[0, 2] * mtx[2][0]));
        mat[2, 3] = Mathf::fma(1.0f, mtx[2][3],
                Mathf::fma(rhs[2, 3], mtx[2][2],
                        Mathf::fma(rhs[1, 3], mtx[2][1], rhs[0, 3] * mtx[2][0])));

        return mat;
    }

    /// @brief Transforms a point
    /// @param vec The point
    /// @return `this * vec`, including the translation
    [[nodiscard]] constexpr Vector3f multVector(const Vector3f &vec) const {
        Vector3f ret;

        ret.x = mtx[0][0] * vec.x + mtx[0][3] + mtx[0][1] * vec.y + mtx[0][2] * vec.z;
        ret.y = mtx[1][0] * vec.x + mtx[1][3] + mtx[1][1] * vec.y + mtx[1][2] * vec.z;
        ret.z = mtx[2][0] * vec.x + mtx[2][3] + mtx[2][1] * vec.y + mtx[2][2] * vec.z;

        return ret;
    }

    /// @addr{0x802303F8}
    /// @brief Transforms a point, as the paired-singles version does
    /// @param vec The point
    /// @return `this * vec`, including the translation
    [[nodiscard]] constexpr Vector3f ps_multVector(const Vector3f &vec) const {
        Vector3f ret;

        ret.x = Mathf::fma(mtx[0][2], vec.z, mtx[0][0] * vec.x) +
                Mathf::fma(mtx[0][3], 1.0f, mtx[0][1] * vec.y);
        ret.y = Mathf::fma(mtx[1][2], vec.z, mtx[1][0] * vec.x) +
                Mathf::fma(mtx[1][3], 1.0f, mtx[1][1] * vec.y);
        ret.z = Mathf::fma(mtx[2][2], vec.z, mtx[2][0] * vec.x) +
                Mathf::fma(mtx[2][3], 1.0f, mtx[2][1] * vec.y);

        return ret;
    }

    /// @addr{0x8059A4F8}
    /// @brief Transforms a direction
    /// @param vec The direction
    /// @return The 3x3 portion times `vec`, without the translation
    [[nodiscard]] constexpr Vector3f multVector33(const Vector3f &vec) const {
        Vector3f ret;

        ret.x = mtx[0][2] * vec.z + (mtx[0][0] * vec.x + mtx[0][1] * vec.y);
        ret.y = mtx[1][2] * vec.z + (mtx[1][0] * vec.x + mtx[1][1] * vec.y);
        ret.z = mtx[2][2] * vec.z + (mtx[2][0] * vec.x + mtx[2][1] * vec.y);

        return ret;
    }

    /// @addr{0x8067EAEC} @addr{0x8022FB04}
    /// @brief Computes the Euler angles of the rotation
    /// @return The rotations around the x, y and z axes in radians, as @ref makeR() takes them
    /// @details Near gimbal lock, where the y rotation is +/-pi/2, the x rotation is set to zero.
    [[nodiscard]] constexpr Vector3f calcRPY() const {
        constexpr f32 GIMBAL_LOCK_THRESHOLD = 0.999999f;

        EGG::Vector3f xAxisBasis = base(0);
        f32 absZ = EGG::Mathf::abs(xAxisBasis.z);

        if (absZ > GIMBAL_LOCK_THRESHOLD) {
            f32 y = xAxisBasis.z / absZ * -HALF_PI;
            f32 z = EGG::Mathf::atan2(-mtx[0][1], -xAxisBasis.z * mtx[0][2]);
            return EGG::Vector3f(0.0f, y, z);
        }

        f32 x = EGG::Mathf::atan2(mtx[2][1], mtx[2][2]);
        f32 y = EGG::Mathf::asin(-xAxisBasis.z);
        f32 z = EGG::Mathf::atan2(xAxisBasis.y, xAxisBasis.x);

        return EGG::Vector3f(x, y, z);
    }

    /// @addr{0x8019A970}
    /// @brief Transforms a direction, as the paired-singles version does
    /// @param vec The direction
    /// @return The 3x3 portion times `vec`, without the translation
    [[nodiscard]] constexpr Vector3f ps_multVector33(const Vector3f &vec) const {
        Vector3f ret;

        ret.x = Mathf::fma(mtx[0][2], vec.z, mtx[0][0] * vec.x + mtx[0][1] * vec.y);
        ret.y = Mathf::fma(mtx[1][2], vec.z, mtx[1][0] * vec.x + mtx[1][1] * vec.y);
        ret.z = Mathf::fma(mtx[2][2], vec.z, mtx[2][0] * vec.x + mtx[2][1] * vec.y);

        return ret;
    }

    /// @addr{0x8022F90C}
    /// @brief Inverts the 3x3 portion
    /// @param out The matrix to write the inverse to
    /// @details Unlike a typical matrix inversion, if the determinant is 0, then this function
    /// writes the identity matrix. Otherwise, the translation of `out` is unchanged.
    constexpr void inverseTo33(Matrix34f &out) const {
        f32 determinant = ((((mtx[2][1] * (mtx[0][2] * mtx[1][0])) +
                                    ((mtx[2][2] * (mtx[0][0] * mtx[1][1])) +
                                            (mtx[2][0] * (mtx[0][1] * mtx[1][2])))) -
                                   (mtx[0][2] * (mtx[2][0] * mtx[1][1]))) -
                                  (mtx[2][2] * (mtx[1][0] * mtx[0][1]))) -
                (mtx[1][2] * (mtx[0][0] * mtx[2][1]));

        if (determinant == 0.0f) {
            out = ident;
            return;
        }

        f32 invDet = 1.0f / determinant;

        out[0, 2] = (mtx[0][1] * mtx[1][2] - mtx[1][1] * mtx[0][2]) * invDet;
        out[1, 2] = -(mtx[0][0] * mtx[1][2] - mtx[0][2] * mtx[1][0]) * invDet;
        out[2, 1] = -(mtx[0][0] * mtx[2][1] - mtx[2][0] * mtx[0][1]) * invDet;
        out[2, 2] = (mtx[0][0] * mtx[1][1] - mtx[1][0] * mtx[0][1]) * invDet;
        out[2, 0] = (mtx[1][0] * mtx[2][1] - mtx[2][0] * mtx[1][1]) * invDet;
        out[0, 0] = (mtx[1][1] * mtx[2][2] - mtx[2][1] * mtx[1][2]) * invDet;
        out[0, 1] = -(mtx[0][1] * mtx[2][2] - mtx[2][1] * mtx[0][2]) * invDet;
        out[1, 0] = -(mtx[1][0] * mtx[2][2] - mtx[2][0] * mtx[1][2]) * invDet;
        out[1, 1] = (mtx[0][0] * mtx[2][2] - mtx[2][0] * mtx[0][2]) * invDet;
    }

    /// @addr{0x80199FC8}
    /// @brief Inverts the affine transform, as the paired-singles version does
    /// @param out The matrix to write the inverse to
    /// @return Whether the matrix is invertible
    /// @details Uses @ref Mathf::finv() for the reciprocal of the determinant.
    /// @warning `out` is unchanged if the matrix isn't invertible.
    constexpr bool ps_inverse(Matrix34f &out) const {
        f32 fVar14 = Mathf::fms(mtx[0][1], mtx[1][2], mtx[1][1] * mtx[0][2]);
        f32 fVar15 = Mathf::fms(mtx[1][1], mtx[2][2], mtx[2][1] * mtx[1][2]);
        f32 fVar13 = Mathf::fms(mtx[2][1], mtx[0][2], mtx[0][1] * mtx[2][2]);
        f32 determinant =
                Mathf::fma(mtx[2][0], fVar14, Mathf::fma(mtx[1][0], fVar13, mtx[0][0] * fVar15));

        if (determinant == 0.0f) {
            return false;
        }

        f32 invDet = EGG::Mathf::finv(determinant);

        out[0, 0] = fVar15 * invDet;
        out[0, 1] = fVar13 * invDet;
        out[1, 0] = Mathf::fms(mtx[1][2], mtx[2][0], mtx[2][2] * mtx[1][0]) * invDet;
        out[1, 1] = Mathf::fms(mtx[2][2], mtx[0][0], mtx[0][2] * mtx[2][0]) * invDet;
        out[2, 0] = Mathf::fms(mtx[1][0], mtx[2][1], mtx[1][1] * mtx[2][0]) * invDet;
        out[2, 1] = Mathf::fms(mtx[0][1], mtx[2][0], mtx[0][0] * mtx[2][1]) * invDet;
        out[2, 2] = Mathf::fms(mtx[0][0], mtx[1][1], mtx[0][1] * mtx[1][0]) * invDet;
        out[0, 2] = fVar14 * invDet;
        out[0, 3] = -Mathf::fma(out[0, 2], mtx[2][3],
                Mathf::fma(out[0, 1], mtx[1][3], out[0, 0] * mtx[0][3]));
        out[1, 2] = Mathf::fms(mtx[0][2], mtx[1][0], mtx[1][2] * mtx[0][0]) * invDet;
        out[1, 3] = -Mathf::fma(out[1, 2], mtx[2][3],
                Mathf::fma(out[1, 1], mtx[1][3], out[1, 0] * mtx[0][3]));
        out[2, 3] = -Mathf::fma(out[2, 2], mtx[2][3],
                Mathf::fma(out[2, 1], mtx[1][3], out[2, 0] * mtx[0][3]));

        return true;
    }

    /// @brief Transposes the 3x3 portion
    /// @return The matrix with its 3x3 portion transposed and its translation unchanged
    [[nodiscard]] constexpr Matrix34f transpose() const {
        Matrix34f ret = *this;

        ret[0, 1] = mtx[1][0];
        ret[0, 2] = mtx[2][0];
        ret[1, 0] = mtx[0][1];
        ret[1, 2] = mtx[2][1];
        ret[2, 0] = mtx[0][2];
        ret[2, 1] = mtx[1][2];

        return ret;
    }

    /// @brief Gets the translation
    /// @return Column 3
    [[nodiscard]] constexpr Vector3f translation() const {
        return Vector3f(mtx[0][3], mtx[1][3], mtx[2][3]);
    }

    /// @addr{0x80537B80}
    /// @brief Gets a column
    /// @param col The column, where 3 is the translation
    /// @return The column
    [[nodiscard]] constexpr Vector3f base(size_t col) const {
        return Vector3f(mtx[0][col], mtx[1][col], mtx[2][col]);
    }

    /// @brief Creates a rotation matrix
    /// @param q The rotation, as a unit quaternion
    /// @return The matrix, with zero translation
    /// @details Wraps @ref makeQ().
    [[nodiscard]] static constexpr Matrix34f fromQ(const Quatf &q) {
        Matrix34f mat;
        mat.makeQ(q);
        return mat;
    }

    /// @brief Creates a matrix from Euler angles and a translation
    /// @param r The rotations around the x, y and z axes in radians, applied in x, y, z order
    /// @param t The translation
    /// @return The matrix
    /// @details Wraps @ref makeRT().
    [[nodiscard]] static constexpr Matrix34f fromRT(const Vector3f &r, const Vector3f &t) {
        Matrix34f mat;
        mat.makeRT(r, t);
        return mat;
    }

    /// @brief Creates a rotation matrix from Euler angles
    /// @param r The rotations around the x, y and z axes in radians, applied in x, y, z order
    /// @return The matrix, with zero translation
    /// @details Wraps @ref makeR().
    [[nodiscard]] static constexpr Matrix34f fromR(const Vector3f &r) {
        Matrix34f mat;
        mat.makeR(r);
        return mat;
    }

    /// @brief Creates a scale matrix
    /// @param s The scale along the x, y and z axes
    /// @return The matrix, with every other element zero
    /// @details Wraps @ref makeS().
    [[nodiscard]] static constexpr Matrix34f fromS(const Vector3f &s) {
        Matrix34f mat;
        mat.makeS(s);
        return mat;
    }

    /// @brief Creates a translation matrix
    /// @param t The translation
    /// @return The matrix, with an identity 3x3 portion
    /// @details Wraps @ref makeT().
    [[nodiscard]] static constexpr Matrix34f fromT(const Vector3f &t) {
        Matrix34f mat;
        mat.makeT(t);
        return mat;
    }

    /// @brief Creates a matrix for a rotation around an axis
    /// @param angle The angle in radians
    /// @param axis The axis, as a unit vector
    /// @return The matrix, with zero translation
    /// @details Wraps @ref setAxisRotation().
    [[nodiscard]] static constexpr Matrix34f fromAxisRotation(f32 angle, const Vector3f &axis) {
        Matrix34f mat;
        mat.setAxisRotation(angle, axis);
        return mat;
    }

    /// @addr{0x80384370}
    /// @brief The identity matrix
    static const Matrix34f ident;

    /// @brief The matrix with every element set to zero
    static const Matrix34f zero;

private:
    /// @brief The elements, accessible by row and column or as a flat array
    union {
        std::array<std::array<f32, 4>, 3> mtx; ///< The elements by row and column
        std::array<f32, 12> a;                 ///< The elements in row-major order
    };
};

inline constexpr Matrix34f Matrix34f::ident(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f);

inline constexpr Matrix34f Matrix34f::zero(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f);

} // namespace Kinoko::EGG
