#include "MapdataPointInfo.hh"

#include "game/system/CourseMap.hh"

namespace Kinoko::System {

MapdataPointInfo::MapdataPointInfo(const SData *data) : m_rawData(data) {
    EGG::RamStream stream =
            EGG::RamStream(data, sizeof(SData) + parse<u16>(data->pointCount) * sizeof(Point));
    read(stream);
}

MapdataPointInfo::~MapdataPointInfo() = default;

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
MapdataPointInfoAccessor::MapdataPointInfoAccessor(const MapSectionHeader *header)
    : MapdataAccessorBase<MapdataPointInfo, MapdataPointInfo::SData>(header) {
    init(sectionData(), sectionCount());
}

MapdataPointInfoAccessor::~MapdataPointInfoAccessor() = default;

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
