#pragma once

#include <egg/math/Matrix.hh>

namespace Kinoko::Field {

/// @brief Houses the internal state of a collision check in terms of the Gilbert–Johnson–Keerthi
/// (GJK) distance algorithm
/// @details This collision check algorithm involves searching for the point on the Minkowski
/// difference of the two shapes closest to the origin. A Minkowski difference of two shapes
/// \f$A\f$ and \f$B\f$ is defined as:
/// \f[ A \ominus B = \{ a - b \mid a \in A,\ b \in B \} \f]
/// In other words, the Minkowski difference is every possible vector you get by subtracting a point
/// in \f$B\f$ from a point in \f$A\f$. Critically, shapes \f$A\f$ and \f$B\f$ intersect if and only
/// if the Minkowski difference contains the origin. For convex shapes, it can become expensive to
/// compute the Minkowski difference for a shape with a large number of vertices. Instead, for each
/// shape the GJK algorithm leverages a support function which can return the extreme point of each
/// shape in a given direction. Thus, we can find the Minkowski difference of \f$A\f$ and \f$B\f$
/// via:
/// \f[ \text{support}_{A \ominus B}(v) = \text{support}_A(v) - \text{support}_B(-v) \f]
/// Each support point is itself a vertex of \f$A \ominus B\f$, so the convex hull of a set of
/// support points sampled in different directions is a simplex inscribed within it:
/// \f[ \text{conv}(\{s_0, \dots, s_n\}) \subseteq A \ominus B, \quad
/// s_i = \text{support}_A(v_i) - \text{support}_B(-v_i) \f]
/// Rather than computing \f$A \ominus B\f$ directly, GJK iteratively grows this simplex by picking
/// new search directions until it encloses the origin (the shapes intersect) or converges on the
/// nearest point to the origin.\n
/// See more: https://en.wikipedia.org/wiki/Gilbert-Johnson-Keerthi_distance_algorithm
struct GJKState {
    /// @brief Default constructor
    /// @details Zero-initializes @ref m_flags, @ref m_idx, @ref m_mask, @ref m_candidateMask, and
    /// @ref m_scales.
    GJKState() : m_flags(0), m_idx(0), m_mask(0), m_candidateMask(0), m_scales{{}} {}

    /// @brief Default destructor
    ~GJKState() = default;

    u32 m_flags; ///< Bitmask indicating which slots are part of the active simplex
    u32 m_idx;   ///< Which slot (0-3) is being filled with a new support point this iteration
    u32 m_mask;  ///< `1 << m_idx`, the bit corresponding to that slot
    u32 m_candidateMask; ///< Candidate simplex bitmask (`m_flags | m_mask`) under evaluation

    /// @brief Maximum number of vertices in a simplex in 3D space (a tetrahedron)
    static constexpr u32 MAX_SIMPLEX_VERTICES = 4;

    /// @brief Number of possible vertex subsets of a simplex, each represented by a bitmask
    static constexpr u32 SIMPLEX_SUBSET_COUNT = 1 << MAX_SIMPLEX_VERTICES;

    /// @brief Minkowski difference points
    std::array<EGG::Vector3f, MAX_SIMPLEX_VERTICES> m_minDiffPts;

    /// @brief Support points for the first object
    std::array<EGG::Vector3f, MAX_SIMPLEX_VERTICES> m_support1;

    /// @brief Support points for the second object
    std::array<EGG::Vector3f, MAX_SIMPLEX_VERTICES> m_support2;

    /// @brief Barycentric weights per simplex subset
    std::array<std::array<f32, MAX_SIMPLEX_VERTICES>, SIMPLEX_SUBSET_COUNT> m_scales;

    /// @brief Bitmask of a full simplex, in which all vertex slots are occupied
    static constexpr u32 FULL_SIMPLEX_MASK = SIMPLEX_SUBSET_COUNT - 1;
};

/// @brief The abstract base class for collision representations of in-game objects
/// @details Implements collision detection between two convex objects via the GJK distance
/// algorithm. Exposes a pure virtual interface so that derived classes can implement their own
/// transformation, radius, and support point calculations.
///
/// @copydetails GJKState
class ObjectCollisionBase {
    /// @brief Grants access to @ref s_dotProductCache so a @ref Host::Context can restore the cache
    /// on context switch
    friend class Host::Context;

public:
    ObjectCollisionBase();
    virtual ~ObjectCollisionBase();

    /// @brief Transforms the collision object by a given matrix and scale
    /// @param mat The transformation matrix to apply to the collision object
    /// @param scale The scale to apply to the collision object
    virtual void transform(const EGG::Matrix34f &mat, const EGG::Vector3f &scale) = 0;

    /// @brief Transforms the collision object by a given matrix and scale, and caches the provided
    /// speed
    /// @param mat The transformation matrix to apply to the collision object
    /// @param scale The scale to apply to the collision object
    /// @param speed The object's movement velocity to cache
    virtual void transform(const EGG::Matrix34f &mat, const EGG::Vector3f &scale,
            const EGG::Vector3f &speed) = 0;

    /// @brief Returns the support point of the collision object in a given direction, i.e. the
    /// object's point with the greatest dot product with `v`
    /// @param v The direction to search in
    /// @return The support point of the collision object in the given direction
    [[nodiscard]] virtual const EGG::Vector3f &getSupport(const EGG::Vector3f &v) const = 0;

    /// @brief Gets the radius of the sphere bounding the collision object in world space
    /// @return The radius of the bounding sphere in world space
    [[nodiscard]] virtual f32 getBoundingRadius() const = 0;

    [[nodiscard]] bool check(const ObjectCollisionBase &rhs, EGG::Vector3f &distance) const;

    /// @beginGetters

    /// @addr{0x80573520}
    /// @brief Gets the current velocity of the associated object
    /// @return The current velocity of the associated object, @ref m_velocity
    [[nodiscard]] const EGG::Vector3f &velocity() const {
        return m_velocity;
    }

    /// @endGetters

protected:
    EGG::Vector3f m_velocity; ///< Velocity of the associated object

private:
    void calcSeparation(const GJKState &state, const ObjectCollisionBase &rhs,
            const EGG::Vector3f &dir, f32 dirLen, EGG::Vector3f &distance) const;
    void calcSimplex(GJKState &state) const;
    void findNearestEnclosingSimplex(GJKState &state, EGG::Vector3f &v) const;
    void getNearestPoint(const GJKState &state, u32 idx, EGG::Vector3f &v) const;
    void getNearestPoint(const GJKState &state, u32 idx, EGG::Vector3f &v0,
            EGG::Vector3f &v1) const;
    [[nodiscard]] bool enclosesOrigin(const GJKState &state, u32 idx) const;
    [[nodiscard]] bool getNearestSimplex(GJKState &state, EGG::Vector3f &v) const;
    [[nodiscard]] bool isValidSimplex(const GJKState &state, u32 idx) const;
    [[nodiscard]] bool inSimplex(const GJKState &state, const EGG::Vector3f &v) const;

    /// @brief Scratch table for the dot products of the Minkowski difference points
    static std::array<std::array<f32, GJKState::MAX_SIMPLEX_VERTICES>,
            GJKState::MAX_SIMPLEX_VERTICES>
            s_dotProductCache;
};

} // namespace Kinoko::Field
