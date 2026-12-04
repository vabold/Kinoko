#include "MapdataStageInfo.hh"

#include "game/system/CourseMap.hh"

namespace Kinoko::System {

MapdataStageInfo::MapdataStageInfo(const SData *data) : m_rawData(data) {
    EGG::RamStream stream = EGG::RamStream(data, sizeof(SData));
    read(stream);
}

void MapdataStageInfo::read(EGG::Stream & /*stream*/) {}

MapdataStageInfoAccessor::MapdataStageInfoAccessor(const MapSectionHeader *header)
    : MapdataAccessorBase<MapdataStageInfo, MapdataStageInfo::SData>(header) {
    init(sectionData(), sectionCount());
}

MapdataStageInfoAccessor::~MapdataStageInfoAccessor() = default;

} // namespace Kinoko::System
