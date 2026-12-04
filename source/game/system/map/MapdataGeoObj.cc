#include "MapdataGeoObj.hh"

namespace Kinoko::System {

/// @brief Constructor
/// @param data Pointer to the raw KMP object data
/// @details Creates a @ref EGG::RamStream from the raw object data and reads the data into the
/// member variables.
MapdataGeoObj::MapdataGeoObj(const SData *data) : m_rawData(data) {
    EGG::RamStream stream = EGG::RamStream(data, sizeof(SData));
    read(stream);
}

/// @brief Default destructor
MapdataGeoObj::~MapdataGeoObj() = default;

/// @brief Reads the object data from the given stream
/// @param stream The stream to read from
void MapdataGeoObj::read(EGG::RamStream &stream) {
    m_id = stream.read_u16();
    stream.skip(2);
    m_pos.read(stream);
    m_rot.read(stream);
    m_scale.read(stream);
    m_pathId = stream.read_s16();

    for (auto &setting : m_settings) {
        setting = stream.read_u16();
    }

    m_presenceFlag = stream.read_u16();
}

/// @brief Constructor
/// @param header Pointer to the header of the GOBJ section
MapdataGeoObjAccessor::MapdataGeoObjAccessor(const MapSectionHeader *header)
    : MapdataAccessorBase<MapdataGeoObj, MapdataGeoObj::SData>(header) {
    init(sectionData(), sectionCount());
}

/// @brief Default virtual destructor
MapdataGeoObjAccessor::~MapdataGeoObjAccessor() = default;

} // namespace Kinoko::System
