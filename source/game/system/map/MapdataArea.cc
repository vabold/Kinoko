#include "MapdataArea.hh"

#include "game/system/CourseMap.hh"

#include <egg/math/Quat.hh>

namespace Kinoko::System {

/// @addr{0x80516050}
/// @brief Constructor that parses the raw area data
/// @param data Pointer to the raw area data
/// @param index Index of the entry in the AREA section of the KMP
/// @details Creates a @ref EGG::RamStream to read the raw area data, taking into account the KMP
/// file format version which may or may not contain rail indices in the `AREA` section. Initializes
/// @ref m_boundingRadiusSq, @ref m_ellipseRatio, and @ref m_ellipseRadiusSq to zero. Also zeroes
/// @ref m_dimensions and the orientation vectors.
MapdataAreaBase::MapdataAreaBase(const SData *data, s16 index) : m_rawData(data), m_index(index) {
    EGG::RamStream stream = EGG::RamStream(data,
            CourseMap::Instance()->hasRailIdx() ? sizeof(SData) : sizeof(SData) - 4);
    read(stream);

    m_boundingRadiusSq = 0.0f;
    m_ellipseRatio = 0.0f;
    m_ellipseRadiusSq = 0.0f;
    m_dimensions = EGG::Vector3f::zero;
    m_right = EGG::Vector3f::zero;
    m_up = EGG::Vector3f::zero;
    m_forward = EGG::Vector3f::zero;
}

/// @brief Default destructor
MapdataAreaBase::~MapdataAreaBase() = default;

/// @brief Parses the raw area data from the provided stream
/// @param stream The stream from which to read the raw area data
/// @note Earlier revisions of the KMP file format do not include the rail ID field. Even though all
/// vanilla course KMP files have revision 2520, we add this check for posterity's sake.
void MapdataAreaBase::read(EGG::RamStream &stream) {
    stream.skip(1);
    m_type = static_cast<Type>(stream.read_s8());
    stream.skip(1);
    m_priority = stream.read_u8();
    m_position.read(stream);
    m_rotation.read(stream);
    m_scale.read(stream);

    for (auto &param : m_params) {
        param = stream.read_s16();
    }

    if (CourseMap::Instance()->hasRailIdx()) {
        m_railId = stream.read_s8();
    }
}

/// @addr{0x805160B0}
/// @brief Tests whether the provided position lies within the area
/// @param pos The position to check
/// @return `true` if the position lies within the area, `false` otherwise
/// @details Performs a preliminary check using the bounding sphere before invoking the more
/// detailed @ref testImpl() virtual function.
bool MapdataAreaBase::test(const EGG::Vector3f &pos) const {
    return (m_position - pos).squaredLength() > m_boundingRadiusSq ? false : testImpl(pos);
}

/// @addr{0x80516168}
/// @brief Fetches the @ref MapdataPointInfo for the associated rail, if any
/// @return Pointer to the @ref MapdataPointInfo for the associated rail, or `nullptr` if none
/// exists
/// @note Earlier revisions of the KMP file format do not include the rail ID field. Even though all
/// vanilla course KMP files have revision 2520, we add this check for posterity's sake.
const MapdataPointInfo *MapdataAreaBase::getPointInfo() const {
    auto *courseMap = CourseMap::Instance();
    if (!courseMap->hasRailIdx()) {
        return nullptr;
    }

    return courseMap->getPointInfo(m_railId);
}

/// @addr{0x80516220}
/// @brief Constructor
/// @param data Pointer to the raw area data
/// @param index Index of the entry in the AREA section of the KMP
/// @details Initializes @ref m_dimensions to half of `10000.0f` units times @ref m_scale along
/// the X and Z axes, and the full `10000.0f` units times @ref m_scale along the Y axis. Computes
/// @ref m_boundingRadiusSq by getting the squared length of @ref m_dimensions. Initializes the
/// world orientation vectors based on the area's @ref m_rotation.
MapdataAreaBox::MapdataAreaBox(const SData *data, s16 index) : MapdataAreaBase(data, index) {
    m_dimensions.x = 0.5f * (10000.0f * m_scale.x);
    m_dimensions.y = 10000.0f * m_scale.y;
    m_dimensions.z = 0.5f * (10000.0f * m_scale.z);
    m_boundingRadiusSq = m_dimensions.squaredLength();

    EGG::Quatf rotation = EGG::Quatf::FromRPY(DEG2RAD * m_rotation.x, DEG2RAD * m_rotation.y,
            DEG2RAD * m_rotation.z);

    m_right = rotation.rotateVector(EGG::Vector3f::ex);
    m_up = rotation.rotateVector(EGG::Vector3f::ey);
    m_forward = rotation.rotateVector(EGG::Vector3f::ez);
}

/// @brief Default virtual destructor
MapdataAreaBox::~MapdataAreaBox() = default;

/// @addr{0x805163F4}
/// @copydoc MapdataAreaBase::testImpl()
/// @details Computes the relative position of `pos` with respect to @ref m_position. If the
/// relative position lies outside the box's dimensions along any axis, the function returns
/// `false`. Otherwise, it returns `true`.
bool MapdataAreaBox::testImpl(const EGG::Vector3f &pos) const {
    EGG::Vector3f relPos = pos - m_position;

    f32 u = relPos.dot(m_up);
    if (u > m_dimensions.y || u < 0.0f) {
        return false;
    }

    f32 r = relPos.dot(m_right);
    if (r > m_dimensions.x || r < -m_dimensions.x) {
        return false;
    }

    f32 f = relPos.dot(m_forward);
    if (f > m_dimensions.z || f < -m_dimensions.z) {
        return false;
    }

    return true;
}

/// @addr{0x805164FC}
/// @brief Constructor
/// @param data Pointer to the raw area data
/// @param index Index of the entry in the AREA section of the KMP
/// @details Initializes @ref m_dimensions to `5000.0f` units times @ref m_scale. Computes @ref
/// m_ellipseRadiusSq and @ref m_boundingRadiusSq based on the dimensions. Initializes @ref
/// m_ellipseRatio based on the ratio between the X and Z-axis scales. Computes the world
/// orientation vectors based on the area's @ref m_rotation.
MapdataAreaCylinder::MapdataAreaCylinder(const SData *data, s16 index)
    : MapdataAreaBase(data, index) {
    m_dimensions = m_scale * 5000.0f;
    m_ellipseRadiusSq = m_dimensions.x * m_dimensions.x;
    m_boundingRadiusSq = m_dimensions.x * m_dimensions.x + m_dimensions.z * m_dimensions.z;
    m_ellipseRatio = m_scale.x / m_scale.z;

    EGG::Quatf rotation = EGG::Quatf::FromRPY(DEG2RAD * m_rotation.x, DEG2RAD * m_rotation.y,
            DEG2RAD * m_rotation.z);

    m_right = rotation.rotateVector(EGG::Vector3f::ex);
    m_up = rotation.rotateVector(EGG::Vector3f::ey);
    m_forward = rotation.rotateVector(EGG::Vector3f::ez);
}

/// @brief Default virtual destructor
MapdataAreaCylinder::~MapdataAreaCylinder() = default;

/// @addr{0x80516688}
/// @copydoc MapdataAreaBase::testImpl()
/// @details Computes the relative position of `pos` with respect to @ref m_position. Returns
/// `false` if the position lies above the top of the cylinder (there is no lower bound), or outside
/// its elliptical cross-section. Otherwise, returns `true`.
bool MapdataAreaCylinder::testImpl(const EGG::Vector3f &pos) const {
    EGG::Vector3f relPos = pos - m_position;

    if (relPos.dot(m_up) > m_dimensions.y) {
        return false;
    }

    f32 f = m_ellipseRatio * relPos.dot(m_forward);
    f32 r = relPos.dot(m_right);
    if (r * r + f * f > m_ellipseRadiusSq) {
        return false;
    }

    return true;
}

/// @addr{0x80515E50}
/// @brief Constructor
/// @param header Pointer to the header of the AREA section
/// @details Constructs all entries and allocates @ref m_sortedEntries, which will house sorted
/// entries via a separate call to @ref sort().
MapdataAreaAccessor::MapdataAreaAccessor(const MapSectionHeader *header)
    : MapdataAccessorBase<MapdataAreaBase, MapdataAreaBase::SData>(header) {
    init(sectionData(), sectionCount());

    m_sortedEntries = owning_span<MapdataAreaBase *>(size());
}

/// @addr{0x80518BDC}
/// @brief Default virtual destructor
MapdataAreaAccessor::~MapdataAreaAccessor() = default;

/// @brief Constructs all AREA entries based off the raw AREA section data
/// @param start Pointer to the start of the raw data
/// @param count The number of entries in the AREA section
/// @details Iterates over the raw `AREA` section data, keeping in mind that the rail index is not
/// present in KMP file format versions prior to 2200. For each entry, constructs the appropriate
/// @ref MapdataAreaBase derived object based on the @ref MapdataAreaBase::Shape.
void MapdataAreaAccessor::init(const MapdataAreaBase::SData *start, u16 count) {
    if (count != 0) {
        m_entries.reserve(count);
    }

    for (u16 i = 0; i < count; ++i) {
        // Iterators will be wrong for versions < 2200, so we need to factor out the new members
        const MapdataAreaBase::SData *data = CourseMap::Instance()->hasRailIdx() ?
                &start[i] :
                reinterpret_cast<const MapdataAreaBase::SData *>(
                        reinterpret_cast<uintptr_t>(start) +
                        i * (sizeof(MapdataAreaBase::SData) - 4));

        // Reading this is safe because 8-bit integers are immune to endianness issues
        MapdataAreaBase::Shape shape = static_cast<MapdataAreaBase::Shape>(data->shape);

        switch (shape) {
        case MapdataAreaBase::Shape::Box:
            m_entries.push_back(EGG::egg_new<MapdataAreaBox>(data, i));
            break;
        case MapdataAreaBase::Shape::Cylinder:
            m_entries.push_back(EGG::egg_new<MapdataAreaCylinder>(data, i));
            break;
        default:
            PANIC("Invalid area shape!");
            break;
        }
    }
}

/// @addr{0x80515F8C}
/// @brief Sorts the `AREA` entries by priority in descending order
/// @details Performs insertion sort such that entries are ordered by priority in descending order.
/// The result is stored in @ref m_sortedEntries.
void MapdataAreaAccessor::sort() {
    for (size_t i = 0; i < size(); ++i) {
        m_sortedEntries[i] = get(i);
    }

    for (size_t i = 1; i < size(); ++i) {
        MapdataAreaBase *entry = m_sortedEntries[i];
        size_t j = i;
        for (; j > 0 && m_sortedEntries[j - 1]->priority() < entry->priority(); --j) {
            m_sortedEntries[j] = m_sortedEntries[j - 1];
        }
        m_sortedEntries[j] = entry;
    }
}

} // namespace Kinoko::System
