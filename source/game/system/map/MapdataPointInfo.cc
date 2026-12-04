#include "MapdataPointInfo.hh"

namespace Kinoko::System {

/// @brief Constructor
/// @param data Pointer to the raw route data
/// @details Creates a @ref EGG::RamStream sized to fit the route's header and all of its points,
/// and reads the data into member variables.
MapdataPointInfo::MapdataPointInfo(const SData *data) : m_rawData(data) {
    EGG::RamStream stream =
            EGG::RamStream(data, sizeof(SData) + parse<u16>(data->pointCount) * sizeof(Point));
    read(stream);
}

/// @brief Default destructor
MapdataPointInfo::~MapdataPointInfo() = default;

/// @brief Reads the route data from the given stream
/// @param stream The stream to read from
/// @details Allocates @ref m_points based on the point count, then reads the route settings and
/// each point.
void MapdataPointInfo::read(EGG::RamStream &stream) {
    u16 count = stream.read_u16();

    m_points = owning_span<Point>(count);

    for (auto &setting : m_settings) {
        setting = stream.read_u8();
    }

    for (auto &point : m_points) {
        EGG::Vector3f pos;
        pos.read(stream);

        u16 settings[2];
        settings[0] = stream.read_u16();
        settings[1] = stream.read_u16();

        point = Point(pos, {settings[0], settings[1]});
    }
}

/// @addr{0x80515D3C}
/// @brief Constructor
/// @param header Pointer to the header of the POTI section
MapdataPointInfoAccessor::MapdataPointInfoAccessor(const MapSectionHeader *header)
    : MapdataAccessorBase<MapdataPointInfo, MapdataPointInfo::SData>(header) {
    init(sectionData(), sectionCount());
}

/// @brief Default virtual destructor
MapdataPointInfoAccessor::~MapdataPointInfoAccessor() = default;

/// @brief Constructs all routes from the raw POTI section data
/// @param start Pointer to the raw data of the first route
/// @param count The number of routes in the section
/// @details Routes have a variable number of points, so unlike @ref MapdataAccessorBase::init(),
/// the start of each entry is found by advancing past the previous route's points.
void MapdataPointInfoAccessor::init(const MapdataPointInfo::SData *start, u16 count) {
    if (count != 0) {
        m_entries.reserve(count);
    }

    uintptr_t data = reinterpret_cast<uintptr_t>(start);

    for (u16 i = 0; i < count; ++i) {
        m_entries.push_back(
                EGG::egg_new<MapdataPointInfo>(reinterpret_cast<MapdataPointInfo::SData *>(data)));
        data += m_entries[i]->pointCount() * sizeof(MapdataPointInfo::Point) +
                offsetof(MapdataPointInfo::SData, points);
    }
}

} // namespace Kinoko::System
