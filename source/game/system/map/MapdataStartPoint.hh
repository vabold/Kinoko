#pragma once

#include "game/system/map/MapdataAccessorBase.hh"

#include <egg/math/Vector.hh>

namespace Kinoko::System {

/// @brief Describes a starting point in a course
class MapdataStartPoint {
public:
    /// @brief Represents the raw data structure of a starting point
    struct SData {
        EGG::Vector3f pos; ///< Position of the starting point
        EGG::Vector3f rot; ///< Rotation of the starting point
        // Pre Revision 1831: End of structure
        s16 playerIndex; ///< Index of the player starting at this point
    };

    MapdataStartPoint(const SData *data);
    ~MapdataStartPoint();

    void read(EGG::RamStream &stream);
    void findKartStartPoint(EGG::Vector3f &pos, EGG::Vector3f &rot, u8 placement,
            u8 playerCount) const;

    /// @beginGetters

    /// @brief Gets the position of the starting point
    /// @return The position of the starting point, @ref m_position
    [[nodiscard]] const EGG::Vector3f &position() const {
        return m_position;
    }

    /// @brief Gets the rotation of the starting point
    /// @return The rotation of the starting point, @ref m_rotation
    [[nodiscard]] const EGG::Vector3f &rotation() const {
        return m_rotation;
    }

    /// @endGetters

private:
    [[maybe_unused]] const SData *const m_rawData; ///< Pointer to the raw starting point data
    EGG::Vector3f m_position;                      ///< Position of the starting point
    EGG::Vector3f m_rotation;                      ///< Rotation of the starting point
    s16 m_playerIndex; ///< Index of the player starting at this point (`0` before revision 1831)
};

/// @brief Provides access to entries in the `KTPT` section of the course KMP
class MapdataStartPointAccessor
    : public MapdataAccessorBase<MapdataStartPoint, MapdataStartPoint::SData> {
public:
    MapdataStartPointAccessor(const MapSectionHeader *header);
    ~MapdataStartPointAccessor() override;
};

} // namespace Kinoko::System
