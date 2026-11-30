#include "ObjectCollisionBase.hh"

namespace Kinoko::Field {

/// @brief Default constructor
ObjectCollisionBase::ObjectCollisionBase() = default;

/// @brief Default virtual destructor
ObjectCollisionBase::~ObjectCollisionBase() = default;

/// @addr{0x80834348}
/// @brief Checks for a collision between this object and the provided object using the GJK
/// algorithm
/// @param rhs The other collision object to check against
/// @param distance Out parameter for the distance vector between the two objects
/// @return `true` if a collision is detected, `false` otherwise
/// @details Picks a free slot in the simplex and computes the Minkowski difference between the two
/// objects' support points. Early returns if the shapes are separated by more than the sum of their
/// bounding radii. If the Minkowski difference is already in the simplex or barely improves on the
/// current search direction, then the closest points have been found and returns `true` to indicate
/// a collision has occurred. Otherwise, adds the Minkowski difference to the simplex. Calls @ref
/// getNearestSimplex() to reduce to the smallest sub-simplex nearest the origin and updates the
/// current search direction; if @ref getNearestSimplex() returns `false`, then the simplex encloses
/// the origin, meaning the objects are colliding and returns `true`. If the search direction stops
/// improving, then calls @ref findNearestEnclosingSimplex() to exhaustively find the nearest
/// enclosing simplex and returns `true`. If none of these early returns occurred, then loops again
/// to improve the search direction. This loop repeats until all four simplex slots have been filled
/// or the search direction's magnitude reaches zero, at which point the function returns `false` to
/// indicate that no collision occurred.
bool ObjectCollisionBase::check(const ObjectCollisionBase &rhs, EGG::Vector3f &distance) const {
    // std::sqrt(std::numeric_limits<f32>::max());
    constexpr f32 INITIAL_MAX_VALUE = std::bit_cast<f32>(0x5f7fffff);
    constexpr f32 CONVERGENCE_TOLERANCE = 0.000001f;

    f32 radiusSum = getBoundingRadius() + rhs.getBoundingRadius();
    f32 radiusSumSq = radiusSum * radiusSum;
    f32 dirLen = INITIAL_MAX_VALUE;

    EGG::Vector3f dir = EGG::Vector3f::zero;
    GJKState state;

    do {
        state.m_idx = std::countr_one(state.m_flags);
        state.m_mask = 1u << state.m_idx;

        state.m_support1[state.m_idx] = getSupport(-dir);
        state.m_support2[state.m_idx] = rhs.getSupport(dir);

        EGG::Vector3f minDiffPt = state.m_support1[state.m_idx] - state.m_support2[state.m_idx];
        f32 dirLenSq = dirLen * dirLen;

        f32 dot = dir.dot(minDiffPt);
        if (dot > 0.0f && dot * dot > radiusSumSq * dirLenSq) {
            return false;
        }

        if (inSimplex(state, minDiffPt) || (dirLenSq - dot) < dirLenSq * CONVERGENCE_TOLERANCE) {
            calcSeparation(state, rhs, dir, dirLen, distance);
            return true;
        }

        state.m_minDiffPts[state.m_idx] = minDiffPt;
        state.m_candidateMask = state.m_flags | state.m_mask;

        if (!getNearestSimplex(state, dir)) {
            calcSeparation(state, rhs, dir, dirLen, distance);
            return true;
        }

        dirLen = dir.length();

        if (dirLenSq - dirLen * dirLen <= std::numeric_limits<f32>::epsilon() * dirLenSq) {
            findNearestEnclosingSimplex(state, dir);
            calcSeparation(state, rhs, dir, dir.length(), distance);
            return true;
        }
    } while (state.m_flags < GJKState::FULL_SIMPLEX_MASK &&
            dirLen > std::numeric_limits<f32>::epsilon());

    return false;
}

/// @brief Helper function that computes the separation vector between the two objects' nearest
/// points, each pushed outward along the search direction by its object's bounding radius
/// @param state The current state of the GJK algorithm
/// @param rhs The other collision object being checked against
/// @param dir The current search direction
/// @param dirLen The length to normalize `dir` by
/// @param distance Out parameter for the separation vector between the two objects
void ObjectCollisionBase::calcSeparation(const GJKState &state, const ObjectCollisionBase &rhs,
        const EGG::Vector3f &dir, f32 dirLen, EGG::Vector3f &distance) const {
    EGG::Vector3f v0;
    EGG::Vector3f v1;
    getNearestPoint(state, state.m_flags, v0, v1);

    v0 -= dir * (getBoundingRadius() / dirLen);
    v1 += dir * (rhs.getBoundingRadius() / dirLen);

    distance = v1 - v0;
}

/// @addr{0x80835A8C}
/// @brief Computes the barycentric weights for every subset of the simplex (including the newly
/// added vertex) and caches them in @ref GJKState::m_scales
/// @param state The current state of the GJK algorithm
void ObjectCollisionBase::calcSimplex(GJKState &state) const {
    const u32 idx = state.m_idx;

    for (u32 i = 0, mask = 1; i < GJKState::MAX_SIMPLEX_VERTICES; ++i, mask *= 2) {
        if ((state.m_flags & mask) == 0) {
            continue;
        }

        f32 result = state.m_minDiffPts[i].dot(state.m_minDiffPts[idx]);
        s_dotProductCache[idx][i] = result;
        s_dotProductCache[i][idx] = result;
    }

    state.m_scales[state.m_mask][idx] = 1.0f;
    s_dotProductCache[idx][idx] = state.m_minDiffPts[idx].squaredLength();

    for (u32 i = 0, iMask = 1; i < GJKState::MAX_SIMPLEX_VERTICES; ++i, iMask *= 2) {
        if ((state.m_flags & iMask) == 0) {
            continue;
        }

        u32 iStateMask = iMask | state.m_mask;

        state.m_scales[iStateMask][i] = s_dotProductCache[idx][idx] - s_dotProductCache[idx][i];
        state.m_scales[iStateMask][idx] = s_dotProductCache[i][i] - s_dotProductCache[i][idx];

        for (u32 j = 0, jMask = 1; j < i; ++j, jMask *= 2) {
            if ((state.m_flags & jMask) == 0) {
                continue;
            }

            state.m_scales[jMask | iStateMask][j] = state.m_scales[iStateMask][i] *
                            (s_dotProductCache[i][i] - s_dotProductCache[i][j]) +
                    state.m_scales[iStateMask][idx] *
                            (s_dotProductCache[idx][i] - s_dotProductCache[idx][j]);
            state.m_scales[jMask | iStateMask][i] = state.m_scales[jMask | state.m_mask][j] *
                            (s_dotProductCache[j][j] - s_dotProductCache[i][j]) +
                    state.m_scales[jMask | state.m_mask][idx] *
                            (s_dotProductCache[idx][j] - s_dotProductCache[idx][i]);
            state.m_scales[jMask | iStateMask][idx] = state.m_scales[jMask | iMask][j] *
                            (s_dotProductCache[j][j] - s_dotProductCache[j][idx]) +
                    state.m_scales[jMask | iMask][i] *
                            (s_dotProductCache[i][j] - s_dotProductCache[i][idx]);
        }
    }

    if (state.m_candidateMask != GJKState::FULL_SIMPLEX_MASK) {
        return;
    }

    f32 _1_1 = s_dotProductCache[0][0] - s_dotProductCache[0][1];
    f32 _2_2 = s_dotProductCache[0][0] - s_dotProductCache[0][2];
    f32 _3_2 = s_dotProductCache[0][0] - s_dotProductCache[0][3];
    f32 _0_2 = s_dotProductCache[1][1] - s_dotProductCache[1][0];
    f32 _0_3 = s_dotProductCache[2][1] - s_dotProductCache[2][0];
    f32 _1_2 = s_dotProductCache[3][0] - s_dotProductCache[3][1];
    f32 _1_3 = s_dotProductCache[2][0] - s_dotProductCache[2][1];
    f32 _2_1 = s_dotProductCache[3][0] - s_dotProductCache[3][2];
    f32 _0_1 = s_dotProductCache[3][1] - s_dotProductCache[3][0];
    f32 _2_3 = s_dotProductCache[1][0] - s_dotProductCache[1][2];
    f32 _3_1 = s_dotProductCache[2][0] - s_dotProductCache[2][3];
    f32 _3_3 = s_dotProductCache[1][0] - s_dotProductCache[1][3];

    state.m_scales[15][0] = _0_1 * state.m_scales[14][3] +
            (_0_2 * state.m_scales[14][1] + _0_3 * state.m_scales[14][2]);
    state.m_scales[15][1] = _1_2 * state.m_scales[13][3] +
            (_1_1 * state.m_scales[13][0] + _1_3 * state.m_scales[13][2]);
    state.m_scales[15][2] = _2_1 * state.m_scales[11][3] +
            (_2_2 * state.m_scales[11][0] + _2_3 * state.m_scales[11][1]);
    state.m_scales[15][3] = _3_1 * state.m_scales[7][2] +
            (_3_2 * state.m_scales[7][0] + _3_3 * state.m_scales[7][1]);
}

/// @addr{0x808350E4}
/// @brief Fallback used near convergence to exhaustively find the subset of the candidate simplex
/// whose closest point to the origin (among subsets where that point actually lies within the
/// subset) has the smallest squared length
/// @param state The current state of the GJK algorithm
/// @param v Reference to the vector to store the nearest point to the origin within the enclosing
/// simplex
void ObjectCollisionBase::findNearestEnclosingSimplex(GJKState &state, EGG::Vector3f &v) const {
    f32 min = std::numeric_limits<f32>::max();

    for (u32 mask = state.m_candidateMask; mask != 0; --mask) {
        if (mask != (mask & state.m_candidateMask) || !enclosesOrigin(state, mask)) {
            continue;
        }

        f32 sqLen;
        EGG::Vector3f tmp;
        getNearestPoint(state, mask, tmp);

        sqLen = tmp.squaredLength();
        if (sqLen < min) {
            state.m_flags = mask;
            v = tmp;
            min = sqLen;
        }
    }
}

/// @addr{0x80835F34}
/// @brief Computes the point on the simplex nearest the origin
/// @param state The current state of the GJK algorithm
/// @param idx The index of the simplex subset to compute the nearest point for
/// @param v The vector to store the computed nearest point
/// @details Performs barycentric interpolation of @ref GJKState::m_minDiffPts using the weights for
/// simplex subset `idx`.
void ObjectCollisionBase::getNearestPoint(const GJKState &state, u32 idx, EGG::Vector3f &v) const {
    v.setZero();

    f32 sum = 0.0f;

    for (u32 i = 0, mask = 1; i < GJKState::MAX_SIMPLEX_VERTICES; ++i, mask *= 2) {
        if ((idx & mask) == 0) {
            continue;
        }

        sum += state.m_scales[idx][i];
        v += state.m_minDiffPts[i] * state.m_scales[idx][i];
    }

    v *= 1.0f / sum;
}

/// @addr{0x80835650}
/// @brief Computes the points on each of the two shapes corresponding to the simplex point nearest
/// the origin
/// @param state The current state of the GJK algorithm
/// @param idx The index of the simplex subset to use for barycentric interpolation
/// @param v0 Reference to the vector to store the nearest point on the first shape
/// @param v1 Reference to the vector to store the nearest point on the second shape
/// @details This is done by performing barycentric interpolation of @ref GJKState::m_support1 into
/// `v0` and @ref GJKState::m_support2 into `v1` using the weights for simplex subset `idx`
void ObjectCollisionBase::getNearestPoint(const GJKState &state, u32 idx, EGG::Vector3f &v0,
        EGG::Vector3f &v1) const {
    v0.setZero();
    v1.setZero();
    f32 sum = 0.0f;

    for (u32 i = 0, mask = 1; i < GJKState::MAX_SIMPLEX_VERTICES; ++i, mask *= 2) {
        if ((idx & mask) == 0) {
            continue;
        }

        sum += state.m_scales[idx][i];
        v0 += state.m_support1[i] * state.m_scales[idx][i];
        v1 += state.m_support2[i] * state.m_scales[idx][i];
    }

    v0 *= 1.0f / sum;
    v1 *= 1.0f / sum;
}

/// @addr{0x8083504C}
/// @brief Checks whether the origin's projection onto the affine hull of simplex `idx` lies
/// within that simplex, i.e. all of its barycentric weights (@ref GJKState::m_scales) are
/// positive
/// @param state The current state of the GJK algorithm
/// @param idx The index of the simplex to check
/// @return `true` if the origin's projection lies within the simplex, `false` otherwise
bool ObjectCollisionBase::enclosesOrigin(const GJKState &state, u32 idx) const {
    for (u32 i = 0, mask = 1; i < GJKState::MAX_SIMPLEX_VERTICES; ++i, mask *= 2) {
        if ((idx & mask) && state.m_scales[idx][i] <= 0.0f) {
            return false;
        }
    }

    return true;
}

/// @addr{0x80835304}
/// @brief Selects which subset of the simplex is nearest the origin, updating @ref
/// GJKState::m_flags accordingly and saving the nearest point to the provided `v`
/// @param state The current state of the GJK algorithm
/// @param v Reference to the vector to store the nearest point to the origin within the nearest
/// simplex
/// @return `true` if a valid nearest simplex was found, `false` if no valid subset was found,
/// meaning the current simplex encloses the origin.
bool ObjectCollisionBase::getNearestSimplex(GJKState &state, EGG::Vector3f &v) const {
    calcSimplex(state);

    for (u32 i = state.m_flags; i != 0; --i) {
        if (i != (i & state.m_flags) || !isValidSimplex(state, i | state.m_mask)) {
            continue;
        }

        state.m_flags = i | state.m_mask;
        getNearestPoint(state, state.m_flags, v);
        return true;
    }

    if (isValidSimplex(state, state.m_mask)) {
        state.m_flags = state.m_mask;
        v = state.m_minDiffPts[state.m_idx];

        return true;
    }

    return false;
}

/// @addr{0x808357E4} @addr{0x808359A4}
/// @brief Tests whether simplex subset `idx` is a valid nearest simplex
/// @param state The current state of the GJK algorithm
/// @param idx The index of the simplex subset to test for validity
/// @return `true` if the simplex subset `idx` is valid, `false` otherwise
/// @details Every vertex it includes must have a positive barycentric weight (@ref
/// GJKState::m_scales), and every vertex excluded from it (but present in @ref
/// GJKState::m_candidateMask) must not gain a positive weight if it were added back in.
bool ObjectCollisionBase::isValidSimplex(const GJKState &state, u32 idx) const {
    for (u32 i = 0, mask = 1; i < GJKState::MAX_SIMPLEX_VERTICES; ++i, mask *= 2) {
        if ((state.m_candidateMask & mask) == 0) {
            continue;
        }

        if (idx & mask) {
            if (state.m_scales[idx][i] <= 0.0f) {
                return false;
            }
        } else if (state.m_scales[idx | mask][i] > 0.0f) {
            return false;
        }
    }

    return true;
}

/// @addr{0x808358CC}
/// @brief Checks whether `v` is already a point in the candidate simplex
/// @param state The current state of the GJK algorithm
/// @param v The support point to check against the simplex
/// @return `true` if the support point is already in the simplex, `false` otherwise
/// @details Catches scenarios where the newly computed support point `v` is identical to a point
/// already in the simplex, which would cause the algorithm to loop infinitely.
bool ObjectCollisionBase::inSimplex(const GJKState &state, const EGG::Vector3f &v) const {
    for (u32 i = 0, mask = 1; i < GJKState::MAX_SIMPLEX_VERTICES; ++i, mask *= 2) {
        if ((state.m_candidateMask & mask) && state.m_minDiffPts[i] == v) {
            return true;
        }
    }

    return false;
}

std::array<std::array<f32, GJKState::MAX_SIMPLEX_VERTICES>, GJKState::MAX_SIMPLEX_VERTICES>
        ObjectCollisionBase::s_dotProductCache = {{}};

} // namespace Kinoko::Field
