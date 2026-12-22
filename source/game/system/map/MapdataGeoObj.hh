#pragma once

#include "game/system/map/MapdataAccessorBase.hh"

#include <egg/math/Vector.hh>

namespace Kinoko::System {

/// @brief Describes an object placed in the course (an entry in the `GOBJ` section of the KMP)
class MapdataGeoObj {
public:
    /// @brief Represents the raw data structure of a KMP object
    struct SData {
        u16 id;                 ///< The @ref Field::ObjectId of the object
        EGG::Vector3f position; ///< The position of the object
        EGG::Vector3f rotation; ///< The rotation of the object
        EGG::Vector3f scale;    ///< The scale of the object
        s16 pathId;             ///< The @ref Field::Rail ID of the object, if any
        s16 settings[8];        ///< The settings of the object
        u16 presenceFlag; ///< Controls whether the object is loaded depending on number of players
    };

    MapdataGeoObj(const SData *data);
    ~MapdataGeoObj();

    void read(EGG::RamStream &stream);

    /// @beginGetters

    /// @brief Gets the ID of the object
    /// @return The @ref Field::ObjectId of the object, @ref m_id
    [[nodiscard]] u16 id() const {
        return m_id;
    }

    /// @brief Gets the position of the object
    /// @return The position of the object, @ref m_pos
    [[nodiscard]] const EGG::Vector3f &pos() const {
        return m_pos;
    }

    /// @brief Gets the rotation of the object
    /// @return The rotation of the object, @ref m_rot
    [[nodiscard]] const EGG::Vector3f &rot() const {
        return m_rot;
    }

    /// @brief Gets the scale of the object
    /// @return The scale of the object, @ref m_scale
    [[nodiscard]] const EGG::Vector3f &scale() const {
        return m_scale;
    }

    /// @brief Gets the rail ID of the object
    /// @return The @ref Field::Rail ID of the object, @ref m_pathId
    [[nodiscard]] s16 pathId() const {
        return m_pathId;
    }

    /// @brief Gets the setting of the object at the specified index
    /// @param idx The index of the setting to retrieve
    /// @return The setting of the object at the specified index
    /// @pre `idx` is less than the number of settings (8).
    [[nodiscard]] s16 setting(size_t idx) const {
        ASSERT(idx < m_settings.size());
        return m_settings[idx];
    }

    /// @brief Gets the object's array of settings
    /// @return A const ref to the array of settings for the object, @ref m_settings
    [[nodiscard]] const std::array<s16, 8> &settings() const {
        return m_settings;
    }

    /// @brief Gets the presence flag of the object
    /// @return The presence flag of the object, @ref m_presenceFlag
    [[nodiscard]] u16 presenceFlag() const {
        return m_presenceFlag;
    }

    /// @endGetters

private:
    [[maybe_unused]] const SData *const m_rawData; ///< Pointer to the raw KMP object data
    u16 m_id;                                      ///< The @ref Field::ObjectId of the object
    EGG::Vector3f m_pos;                           ///< The position of the object
    EGG::Vector3f m_rot;                           ///< The rotation of the object
    EGG::Vector3f m_scale;                         ///< The scale of the object
    s16 m_pathId;                  ///< The @ref Field::Rail ID of the object, if any
    std::array<s16, 8> m_settings; ///< The settings of the object
    u16 m_presenceFlag; ///< Controls whether the object is loaded depending on number of players
};

/// @brief Provides access to entries in the `GOBJ` section of the course KMP
class MapdataGeoObjAccessor : public MapdataAccessorBase<MapdataGeoObj, MapdataGeoObj::SData> {
public:
    MapdataGeoObjAccessor(const MapSectionHeader *header);
    ~MapdataGeoObjAccessor() override;
};

} // namespace Kinoko::System
