#include "ObjectCollisionConvexHull.hh"

namespace Kinoko::Field {

/// @addr{0x808364E0}
/// @brief Constructor that creates a convex hull with the provided points
/// @param points Span of vertex positions defining the convex hull
/// @details The base game has the possibility to only provide a count to allocate space.
/// To account for this, we split the base game's constructor into two overloads.
/// This overload enables conversion from std::array into a span, which initializes the points.
/// Initializes @ref m_scaledRadius to @ref INIT_RADIUS.
/// @warning The game stores the point array size as a single byte, so the number of points must
/// be less than 256.
ObjectCollisionConvexHull::ObjectCollisionConvexHull(const std::span<const EGG::Vector3f> &points)
    : m_points(points), m_worldPoints(points.size()), m_scaledRadius(INIT_RADIUS) {
    ASSERT(points.size() < 0x100);
}

/// @addr{0x808365A8}
/// @brief Default virtual destructor
ObjectCollisionConvexHull::~ObjectCollisionConvexHull() = default;

/// @addr{0x808366D0}
/// @copydoc ObjectCollisionBase::transform(const EGG::Matrix34f &, const EGG::Vector3f &)
/// @details Transforms the convex hull's vertices into world space using the provided
/// transformation matrix and scale vector. If the scale is not `1.0f`, a temporary scaling matrix
/// is applied before the transformation.
void ObjectCollisionConvexHull::transform(const EGG::Matrix34f &mat, const EGG::Vector3f &scale) {
    if (scale.x != 1.0f) {
        EGG::Matrix34f temp = EGG::Matrix34f::fromS(EGG::Vector3f(scale.x, scale.x, scale.x));
        temp = mat.multiplyTo(temp);

        for (size_t i = 0; i < m_points.size(); ++i) {
            m_worldPoints[i] = temp.ps_multVector(m_points[i]);
        }
    } else {
        for (size_t i = 0; i < m_points.size(); ++i) {
            m_worldPoints[i] = mat.ps_multVector(m_points[i]);
        }
    }
}

/// @addr{0x808367C4}
/// @copydoc ObjectCollisionBase::transform(const EGG::Matrix34f &, const EGG::Vector3f &,
/// const EGG::Vector3f &)
/// @details Sets @ref m_velocity to the provided `speed`. Transforms the convex hull's vertices
/// into world space using the provided transformation matrix and scale vector. If the scale is not
/// `0.0f`, a temporary scaling matrix is applied before the transformation.
void ObjectCollisionConvexHull::transform(const EGG::Matrix34f &mat, const EGG::Vector3f &scale,
        const EGG::Vector3f &speed) {
    m_velocity = speed;

    if (scale.x == 0.0f) {
        for (size_t i = 0; i < m_points.size(); ++i) {
            m_worldPoints[i] = mat.ps_multVector(m_points[i]);
        }
    } else {
        EGG::Matrix34f temp = EGG::Matrix34f::fromS(EGG::Vector3f(scale.x, scale.x, scale.x));
        temp = mat.multiplyTo(temp);

        for (size_t i = 0; i < m_points.size(); ++i) {
            m_worldPoints[i] = temp.ps_multVector(m_points[i]);
        }
    }
}

/// @addr{0x80836628}
/// @copydoc ObjectCollisionBase::getSupport()
/// @details Finds the vertex of the convex hull that has the greatest dot product with the given
/// direction `v`.
const EGG::Vector3f &ObjectCollisionConvexHull::getSupport(const EGG::Vector3f &v) const {
    const EGG::Vector3f *result = &m_worldPoints[0];
    f32 maxDot = v.dot(*result);

    for (size_t i = 1; i < m_worldPoints.size(); ++i) {
        const auto &iter = m_worldPoints[i];
        f32 iterDot = v.dot(iter);

        if (maxDot < iterDot) {
            result = &iter;
            maxDot = iterDot;
        }
    }

    return *result;
}

/// @addr{0x807F957C}
/// @copybrief ObjectCollisionBase::getBoundingRadius()
/// @return The radius of the bounding sphere, @ref m_scaledRadius
f32 ObjectCollisionConvexHull::getBoundingRadius() const {
    return m_scaledRadius;
}

/// @addr{0x808364E0}
/// @brief Protected constructor that allocates space for a convex hull with `count` vertices
/// @param count Number of points to allocate space for the convex hull
/// @details The base game has the possibility to only provide a count to allocate space.
/// To account for this, we split the base game's constructor into two overloads.
/// This overload enables avoiding immediate point initialization, which is useful for
/// inheritance. Initializes @ref m_scaledRadius to @ref INIT_RADIUS.
/// @warning The game stores the point array size as a single byte, so the number of points must
/// be less than 256.
ObjectCollisionConvexHull::ObjectCollisionConvexHull(size_t count) : m_scaledRadius(INIT_RADIUS) {
    ASSERT(count < 0x100);
    m_points = owning_span<EGG::Vector3f>(count);
    m_worldPoints = owning_span<EGG::Vector3f>(count);
}

} // namespace Kinoko::Field
