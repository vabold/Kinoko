#pragma once

#include "game/system/map/MapdataAccessorBase.hh"

namespace Kinoko::System {

/// @brief Describes the stage information of a course
class MapdataStageInfo {
public:
    /// @brief Represents the raw data structure of the stage information
    struct SData {
        u8 _0[0x1 - 0x0];   ///< Lap count (unused in Kinoko)
        u8 polePosition;    ///< Side of the starting grid that first place starts on
        u8 translationMode; ///< Specifies whether players start closer together
        u8 _3[0xc - 0x3];   ///< Unused in Kinoko
    };

    STATIC_ASSERT(sizeof(SData) == 0xc);

    /// @brief Constructor
    /// @param data Pointer to the raw stage information data
    /// @details Initializes @ref m_rawData to the provided `data`.
    /// @note Unlike other `Mapdata*` classes, this class does not implement a `read()` function.
    /// Since each member of @ref SData is one byte and thus don't need to be byte-swapped, getter
    /// functions can access the fields directly.
    MapdataStageInfo(const SData *data) : m_rawData(data) {}

    /// @brief Default destructor
    ~MapdataStageInfo() = default;

    /// @beginGetters

    /// @brief Gets the pole position side
    /// @return `0` if first place starts on the left side of the grid, `1` if on the right
    [[nodiscard]] u8 polePosition() const {
        return m_rawData->polePosition;
    }

    /// @brief Gets the translation mode
    /// @return The translation mode, @ref SData::translationMode
    [[nodiscard]] u8 translationMode() const {
        return m_rawData->translationMode;
    }

    /// @endGetters

private:
    const SData *const m_rawData; ///< Pointer to the raw stage information data
};

/// @brief Provides access to entries in the `STGI` section of the course KMP
class MapdataStageInfoAccessor
    : public MapdataAccessorBase<MapdataStageInfo, MapdataStageInfo::SData> {
public:
    /// @brief Constructor
    /// @param header Pointer to the header of the STGI section
    MapdataStageInfoAccessor(const MapSectionHeader *header)
        : MapdataAccessorBase<MapdataStageInfo, MapdataStageInfo::SData>(header) {
        init(sectionData(), sectionCount());
    }

    /// @brief Default virtual destructor
    ~MapdataStageInfoAccessor() override = default;
};

} // namespace Kinoko::System
