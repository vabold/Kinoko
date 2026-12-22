#pragma once

#include "game/system/map/MapdataAccessorBase.hh"

#include <egg/math/Vector.hh>

namespace Kinoko::System {

/// @brief Describes a route (an entry in the `POTI` section of the course KMP)
class MapdataPointInfo {
public:
    /// @brief Represents a single point in a route
    struct Point {
        EGG::Vector3f pos;          ///< Position of the point
        std::array<u16, 2> setting; ///< Per-point settings
    };

    STATIC_ASSERT(sizeof(Point) == 0x10);

    /// @brief Represents the raw data structure of a route
    struct SData {
        u16 pointCount; ///< Number of points in the route
        u8 settings[2]; ///< Route settings
        Point points[]; ///< Array of points in the route
    };

    STATIC_ASSERT(sizeof(SData) == 0x4);

    MapdataPointInfo(const SData *data);
    ~MapdataPointInfo();

    void read(EGG::RamStream &stream);

    /// @beginGetters

    /// @brief Gets the number of points in the route
    /// @return The number of points in the route, i.e. the size of @ref m_points
    [[nodiscard]] size_t pointCount() const {
        return m_points.size();
    }

    /// @brief Gets the route setting at the specified index
    /// @param idx The index of the route setting to retrieve
    /// @return The route setting at the specified index
    /// @pre `idx` is less than the number of route settings (2).
    [[nodiscard]] u8 setting(size_t idx) const {
        ASSERT(idx < m_settings.size());
        return m_settings[idx];
    }

    /// @brief Gets the array of route settings
    /// @return A const ref to the array of route settings, @ref m_settings
    [[nodiscard]] const std::array<u8, 2> &settings() const {
        return m_settings;
    }

    /// @brief Gets the points in the route
    /// @return A span of the points in the route, from @ref m_points
    [[nodiscard]] std::span<const Point> points() const {
        return m_points.view();
    }

    /// @endGetters

private:
    [[maybe_unused]] const SData *const m_rawData; ///< Pointer to the raw route data
    std::array<u8, 2> m_settings;                  ///< Route settings
    owning_span<Point> m_points;                   ///< Points in the route
};

/// @brief Provides access to entries in the `POTI` section of the course KMP
class MapdataPointInfoAccessor
    : public MapdataAccessorBase<MapdataPointInfo, MapdataPointInfo::SData> {
public:
    MapdataPointInfoAccessor(const MapSectionHeader *header);
    ~MapdataPointInfoAccessor() override;

private:
    void init(const MapdataPointInfo::SData *start, u16 count);
};

} // namespace Kinoko::System
